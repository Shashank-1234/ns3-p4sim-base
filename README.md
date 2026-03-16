# ns3-base

`ns3-base` is a qualification-task repository for Project 2.1,
"Realistic Traffic Manager and Queueing Architecture for P4 Switch
Simulation in ns-3 (P4sim)".

Current scope:
- Qualification task 1 only: a minimal ns-3 switch skeleton with a
  configurable number of ports and per-egress-port attachable traffic
  management / traffic-control structure.
- No full P4 pipeline, parser, deparser, control plane, or BMv2
  integration in this repository stage.
- No real queue-disc / Traffic Control Layer integration yet. The
  current code provides a per-port traffic-manager seam, not a full
  queueing implementation.

Why this layout:
- ns-3 documents the standard module skeleton as `doc/`, `examples/`,
  `helper/`, `model/`, `test/`, and `CMakeLists.txt`.
- ns-3 also states that third-party libraries are usually added under
  `contrib/`, so this repository is being structured to mirror an
  ns-3-style contrib module from the start.

Learning path for this repo:
- ns-3 manual, "Adding a New Module to ns-3":
  https://www.nsnam.org/docs/release/3.45/manual/html/new-modules.html
- ns-3 GitHub mirror:
  https://github.com/nsnam/ns-3-dev-git
- ns-3 bridge model sources:
  https://github.com/nsnam/ns-3-dev-git/tree/master/src/bridge/model
- ns-3 traffic-control model sources:
  https://github.com/nsnam/ns-3-dev-git/tree/master/src/traffic-control/model
- ns-3 traffic-control examples:
  https://github.com/nsnam/ns-3-dev-git/tree/master/src/traffic-control/examples
- ns-3 queue-disc / traffic-control model docs:
  https://www.nsnam.org/docs/release/3.45/models/html/queue-discs.html
  https://www.nsnam.org/docs/models/html/traffic-control-layer.html
- GSoC 2026 Project 2.1 brief:
  https://github.com/p4lang/gsoc/blob/main/2026/ideas_list.md

Current implementation:
- `model/p4sim-switch-net-device.*`
  top-level switch `NetDevice` that owns logical ports, binds external
  port devices, and receives frames through registered node protocol
  handlers
- `model/p4sim-egress-port.*`
  one logical egress-port object per port
- `model/p4sim-traffic-manager-adapter.*`
  per-port attachable traffic-manager seam that records enqueue state
  and can optionally forward to the bound device
- `model/p4sim-pipeline-stub.*`
  minimal egress-selection stub with `LOOPBACK`, `FIXED_EGRESS`, and
  `DROP_ALL` modes
- `model/p4sim-packet-context.*`
  per-packet metadata envelope for ingress/egress port selection and
  timestamps

Example and test:
- `examples/dummy-switch-basic.cc`
  demonstrates a bound-port receive path using real `CsmaNetDevice`
  ports
- `test/p4sim-switch-smoke-test.cc`
  checks the structural injection path and fixed-egress selection

Architecture summary:
- `P4SimSwitchNetDevice` is the top-level switch shell
- each logical egress port is represented by `P4SimEgressPort`
- each egress port can attach its own `P4SimTrafficManagerAdapter`
- `P4SimPipelineStub` makes the ingress-to-egress decision
- `P4SimPacketContext` carries packet and port metadata through the
  switch

Current packet path:
1. an external bound port device delivers a frame to the switch through
   a registered node protocol handler
2. `P4SimSwitchNetDevice` maps that device to a logical ingress port
3. `P4SimPacketContext` is created
4. `P4SimPipelineStub` selects the egress port
5. the selected `P4SimEgressPort` hands the packet to its attached
   `P4SimTrafficManagerAdapter`
6. the adapter records enqueue state and can optionally forward to the
   attached external device

Build workflow:
- keep this repository separate from the ns-3 source tree
- link it into an ns-3 checkout as `contrib/ns3-base`
- build from the ns-3 top level

Example build/run:

```bash
cd /path/to/ns-3-dev
./ns3 configure --enable-examples --enable-tests
./ns3 build -j$(nproc)
./ns3 run dummy-switch-basic
```

Current example output:

```text
accepted=1
ports=2
selected-egress=1
bound-port-type=ns3::CsmaNetDevice
```

Documentation:
- `doc/architecture.md`
  implementation-accurate architecture description
- `doc/qualification-plan.md`
  current task-1 plan and remaining work
