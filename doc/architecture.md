# Architecture for Qualification Task 1

## Scope

This document describes the code that exists now for qualification task
1.

The task asks for:
- a minimal dummy switch model in ns-3
- a configurable number of ports
- a per-egress-port traffic-manager / traffic-control attachment point
- emphasis on port-level `NetDevice` structure rather than full packet
  processing

Requirement source:
- https://github.com/p4lang/gsoc/blob/main/2026/ideas_list.md

This document does not try to describe the full summer project. It only
describes the current implementation in this repository.

## Module layout

The repository follows the standard ns-3 module shape:
- `model/`
- `examples/`
- `test/`
- `doc/`
- `CMakeLists.txt`

That matches ns-3's documented layout for new modules and contrib code.

Source:
- https://www.nsnam.org/docs/release/3.45/manual/html/new-modules.html

## Implemented classes

### `P4SimPacketContext`

Files:
- `model/p4sim-packet-context.h`
- `model/p4sim-packet-context.cc`

Current role:
- hold the packet pointer
- hold the L2 protocol value
- hold source and destination addresses
- hold `ingressPort` and `egressPort`
- hold `ingressTimestamp` and `enqueueTimestamp`

It does not currently carry parser metadata, queue ids, PSA metadata, or
traffic class state.

### `P4SimPipelineStub`

Files:
- `model/p4sim-pipeline-stub.h`
- `model/p4sim-pipeline-stub.cc`

Current role:
- choose the egress port for a packet context

Supported modes:
- `LOOPBACK`
- `FIXED_EGRESS`
- `DROP_ALL`

Current behavior:
- `LOOPBACK` sets `egressPort = ingressPort`
- `FIXED_EGRESS` sets `egressPort = m_fixedEgressPort`
- `DROP_ALL` rejects the packet

This object does not parse packets and does not implement P4 or PSA
pipeline logic.

### `P4SimTrafficManagerAdapter`

Files:
- `model/p4sim-traffic-manager-adapter.h`
- `model/p4sim-traffic-manager-adapter.cc`

Current role:
- act as the per-egress-port attachable traffic-manager seam
- remember the last enqueued packet context
- optionally forward the packet to the attached `NetDevice`

Current behavior:
- `Attach()` stores the bound `NetDevice`
- `Enqueue()` stores `enqueueTimestamp` and remembers the last context
- if `SetForwardToAttachedDevice(true)` has been set and a device is
  attached, `Enqueue()` calls `m_device->SendFrom(...)`

Important boundary:
- this is not yet connected to ns-3's Traffic Control Layer
- there is no `QueueDisc`, scheduler, shaping, or drop policy here

### `P4SimEgressPort`

Files:
- `model/p4sim-egress-port.h`
- `model/p4sim-egress-port.cc`

Current role:
- represent one logical egress port
- bind a port index to an external `NetDevice`
- hold one attached `P4SimTrafficManagerAdapter`

Current behavior:
- `Bind()` stores the port index and bound device
- `SetTrafficManager()` stores the traffic manager and attaches the
  current bound device to it
- `Send()` forwards the packet context to the attached traffic manager

### `P4SimSwitchNetDevice`

Files:
- `model/p4sim-switch-net-device.h`
- `model/p4sim-switch-net-device.cc`

Current role:
- act as the top-level switch `NetDevice`
- own the logical egress-port objects
- bind external port devices
- register receive handlers on the owning node
- translate inbound frames into `P4SimPacketContext`
- dispatch traffic to the selected egress port

Current behavior:
- `SetNumPorts()` preallocates logical egress-port slots
- `AddPortDevice()` accepts only devices with MAC-48 addresses and
  `SupportsSendFrom() == true`
- `AddPortDevice()` binds the external device to a free logical port
- `SetNode()` and `AddPortDevice()` register protocol handlers on the
  owning `Node`
- `ReceiveFromDevice()` maps the incoming `NetDevice` back to a logical
  ingress port and injects the packet into the switch path
- `InjectPacket()` creates a `P4SimPacketContext`, asks the pipeline to
  choose an egress port, and sends the context to that egress port

`GetChannel()` currently returns `nullptr`. The switch does not expose a
virtual bridged channel object at this stage.

## Packet paths

There are two packet-entry paths in the current code.

### 1. Synthetic injection path

Used by:
- `test/p4sim-switch-smoke-test.cc`

Path:
1. caller invokes `P4SimSwitchNetDevice::InjectPacket(...)`
2. switch creates `P4SimPacketContext`
3. `P4SimPipelineStub::SelectEgressPort(...)` chooses or rejects egress
4. selected `P4SimEgressPort::Send(...)` calls the attached traffic
   manager
5. `P4SimTrafficManagerAdapter::Enqueue(...)` records the context and
   may forward to the attached device if enabled

### 2. Bound-port receive path

Used by:
- `examples/dummy-switch-basic.cc`

Path:
1. an external port device receives a frame
2. the switch node's registered protocol handler invokes
   `P4SimSwitchNetDevice::ReceiveFromDevice(...)`
3. the switch finds the logical ingress port for that external device
4. the switch calls `InjectPacket(...)`
5. normal egress-port / traffic-manager handling continues

This is modeled after the same ns-3 mechanism used by
`BridgeNetDevice`: a virtual switch-like device binds external port
devices and registers protocol handlers on the owning node.

Reference source:
- https://github.com/nsnam/ns-3-dev-git/tree/master/src/bridge/model

## Example that currently works

File:
- `examples/dummy-switch-basic.cc`

What the example does:
- creates two terminal nodes and one switch node
- connects each terminal to the switch node with `CsmaHelper`
- creates one `P4SimSwitchNetDevice` on the switch node
- configures the switch with a configurable logical port count
- binds the two switch-side `CsmaNetDevice`s as port devices
- sets the pipeline mode from CLI
- attaches one traffic-manager adapter per logical egress port
- sends one packet from terminal 0 toward terminal 1

Current observed output for the default run:
- `accepted=1`
- `ports=2`
- `pipeline-mode=fixed`
- `selected-egress=1`
- `bound-port-type=ns3::CsmaNetDevice`

That output proves:
- the switch accepted a packet through the bound-port path
- the switch had two logical ports
- the pipeline selected port `1`
- port `1` was bound to a real external `CsmaNetDevice`

## Test coverage

File:
- `test/p4sim-switch-smoke-test.cc`

The current smoke test checks:
- the switch can be configured with four ports
- traffic managers can be attached to logical ports `0` and `3`
- synthetic injection through ingress port `0` succeeds
- fixed-egress mode chooses egress port `3`
- the attached traffic manager records the enqueued context

The test does not exercise the bound-port receive path. That path is
demonstrated by the example.

## Deliberate non-features

The following are not implemented yet:
- queue disciplines
- ns-3 Traffic Control Layer integration
- serialization delay
- ingress or egress pipeline delay
- MAC learning
- flooding
- multicast replication
- full L2 forwarding behavior
- full bridge channel modeling
- full packet parsing or P4 execution
- control-plane support

These omissions are deliberate. The current code is a structural
skeleton, not a complete switch model.

## Relationship to official ns-3 code

Two official ns-3 references shaped the current implementation:

1. Module layout and contrib-style organization
- https://www.nsnam.org/docs/release/3.45/manual/html/new-modules.html

2. Bridge-style device binding and packet interception
- https://github.com/nsnam/ns-3-dev-git/tree/master/src/bridge/model

The current implementation is inspired by those patterns, but it does
not claim feature parity with `BridgeNetDevice`.
