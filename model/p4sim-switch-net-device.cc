#include "p4sim-switch-net-device.h"

#include "ns3/channel.h"
#include "ns3/mac48-address.h"
#include "ns3/node.h"
#include "ns3/simulator.h"

namespace ns3
{

NS_OBJECT_ENSURE_REGISTERED(P4SimSwitchNetDevice);

TypeId
P4SimSwitchNetDevice::GetTypeId()
{
    static TypeId tid = TypeId("ns3::P4SimSwitchNetDevice")
                            .SetParent<NetDevice>()
                            .SetGroupName("Network")
                            .AddConstructor<P4SimSwitchNetDevice>();
    return tid;
}

P4SimSwitchNetDevice::P4SimSwitchNetDevice()
    : m_ifIndex(0),
      m_mtu(1500),
      m_registeredPortCount(0)
{
}

void
P4SimSwitchNetDevice::SetNumPorts(uint32_t numPorts)
{
    EnsurePortCapacity(numPorts);
}

uint32_t
P4SimSwitchNetDevice::GetNumPorts() const
{
    return m_egressPorts.size();
}

bool
P4SimSwitchNetDevice::AddPortDevice(Ptr<NetDevice> portDevice)
{
    if (portDevice == nullptr)
    {
        return false;
    }
    if (!Mac48Address::IsMatchingType(portDevice->GetAddress()) || !portDevice->SupportsSendFrom())
    {
        return false;
    }

    int32_t freeIndex = FindPortIndex(nullptr);
    if (freeIndex < 0)
    {
        EnsurePortCapacity(m_portDevices.size() + 1);
        freeIndex = static_cast<int32_t>(m_portDevices.size() - 1);
    }
    const uint32_t portIndex = static_cast<uint32_t>(freeIndex);
    m_portDevices[portIndex] = portDevice;
    m_egressPorts[portIndex]->Bind(portIndex, portDevice);
    if (m_address == Mac48Address())
    {
        m_address = Mac48Address::ConvertFrom(portDevice->GetAddress());
    }
    RegisterPortHandlers();
    return true;
}

void
P4SimSwitchNetDevice::SetPipeline(Ptr<P4SimPipelineStub> pipeline)
{
    m_pipeline = pipeline;
}

Ptr<P4SimPipelineStub>
P4SimSwitchNetDevice::GetPipeline() const
{
    return m_pipeline;
}

bool
P4SimSwitchNetDevice::SetEgressTrafficManager(uint32_t portIndex,
                                              Ptr<P4SimTrafficManagerAdapter> trafficManager)
{
    if (portIndex >= m_egressPorts.size() || m_egressPorts[portIndex] == nullptr)
    {
        return false;
    }

    m_egressPorts[portIndex]->SetTrafficManager(trafficManager);
    return true;
}

Ptr<P4SimEgressPort>
P4SimSwitchNetDevice::GetEgressPort(uint32_t portIndex) const
{
    if (portIndex >= m_egressPorts.size())
    {
        return nullptr;
    }
    return m_egressPorts[portIndex];
}

bool
P4SimSwitchNetDevice::InjectPacket(uint32_t ingressPort,
                                   Ptr<Packet> packet,
                                   uint16_t protocol,
                                   const Address& source,
                                   const Address& destination)
{
    if (packet == nullptr || m_pipeline == nullptr || ingressPort >= m_egressPorts.size())
    {
        return false;
    }

    Ptr<P4SimPacketContext> context = CreateObject<P4SimPacketContext>();
    context->packet = packet->Copy();
    context->protocol = protocol;
    context->source = source;
    context->destination = destination;
    context->ingressPort = ingressPort;
    context->ingressTimestamp = Simulator::Now();

    if (!m_pipeline->SelectEgressPort(context, m_egressPorts.size()))
    {
        return false;
    }

    Ptr<P4SimEgressPort> egressPort = GetEgressPort(context->egressPort);
    return egressPort != nullptr && egressPort->Send(context);
}

void
P4SimSwitchNetDevice::ReceiveFromDevice(Ptr<NetDevice> incomingPort,
                                        Ptr<const Packet> packet,
                                        uint16_t protocol,
                                        const Address& source,
                                        const Address& destination,
                                        PacketType packetType)
{
    if (!m_promiscRxCallback.IsNull())
    {
        m_promiscRxCallback(this, packet, protocol, source, destination, packetType);
    }

    if (packetType == PACKET_HOST && Mac48Address::IsMatchingType(destination) &&
        Mac48Address::ConvertFrom(destination) == m_address && !m_rxCallback.IsNull())
    {
        m_rxCallback(this, packet, protocol, source);
        return;
    }

    const int32_t ingressPort = FindPortIndex(incomingPort);
    if (ingressPort < 0)
    {
        return;
    }

    InjectPacket(static_cast<uint32_t>(ingressPort),
                 packet->Copy(),
                 protocol,
                 source,
                 destination);
}

bool
P4SimSwitchNetDevice::RegisterPortHandlers()
{
    if (m_node == nullptr)
    {
        return false;
    }

    for (std::size_t i = m_registeredPortCount; i < m_portDevices.size(); ++i)
    {
        const auto& portDevice = m_portDevices[i];
        if (portDevice == nullptr)
        {
            continue;
        }
        m_node->RegisterProtocolHandler(MakeCallback(&P4SimSwitchNetDevice::ReceiveFromDevice, this),
                                        0,
                                        portDevice,
                                        true);
        m_registeredPortCount = i + 1;
    }
    return true;
}

int32_t
P4SimSwitchNetDevice::FindPortIndex(Ptr<NetDevice> portDevice) const
{
    for (std::size_t i = 0; i < m_portDevices.size(); ++i)
    {
        if (m_portDevices[i] == portDevice)
        {
            return static_cast<int32_t>(i);
        }
    }
    return -1;
}

void
P4SimSwitchNetDevice::SetIfIndex(uint32_t index)
{
    m_ifIndex = index;
}

uint32_t
P4SimSwitchNetDevice::GetIfIndex() const
{
    return m_ifIndex;
}

Ptr<Channel>
P4SimSwitchNetDevice::GetChannel() const
{
    return nullptr;
}

void
P4SimSwitchNetDevice::SetAddress(Address address)
{
    m_address = address;
}

Address
P4SimSwitchNetDevice::GetAddress() const
{
    return m_address;
}

bool
P4SimSwitchNetDevice::SetMtu(uint16_t mtu)
{
    m_mtu = mtu;
    return true;
}

uint16_t
P4SimSwitchNetDevice::GetMtu() const
{
    return m_mtu;
}

bool
P4SimSwitchNetDevice::IsLinkUp() const
{
    return true;
}

void
P4SimSwitchNetDevice::AddLinkChangeCallback(Callback<void> callback)
{
    m_linkChangeCallbacks.push_back(callback);
}

bool
P4SimSwitchNetDevice::IsBroadcast() const
{
    return true;
}

Address
P4SimSwitchNetDevice::GetBroadcast() const
{
    return Mac48Address("ff:ff:ff:ff:ff:ff");
}

bool
P4SimSwitchNetDevice::IsMulticast() const
{
    return true;
}

Address
P4SimSwitchNetDevice::GetMulticast(Ipv4Address multicastGroup) const
{
    return Mac48Address::GetMulticast(multicastGroup);
}

Address
P4SimSwitchNetDevice::GetMulticast(Ipv6Address multicastGroup) const
{
    return Mac48Address::GetMulticast(multicastGroup);
}

bool
P4SimSwitchNetDevice::IsPointToPoint() const
{
    return false;
}

bool
P4SimSwitchNetDevice::IsBridge() const
{
    return true;
}

bool
P4SimSwitchNetDevice::Send(Ptr<Packet> packet, const Address& destination, uint16_t protocolNumber)
{
    return SendFrom(packet, m_address, destination, protocolNumber);
}

bool
P4SimSwitchNetDevice::SendFrom(Ptr<Packet> packet,
                               const Address& source,
                               const Address& destination,
                               uint16_t protocolNumber)
{
    return InjectPacket(0, packet, protocolNumber, source, destination);
}

Ptr<Node>
P4SimSwitchNetDevice::GetNode() const
{
    return m_node;
}

void
P4SimSwitchNetDevice::SetNode(Ptr<Node> node)
{
    m_node = node;
    m_registeredPortCount = 0;
    RegisterPortHandlers();
}

bool
P4SimSwitchNetDevice::NeedsArp() const
{
    return false;
}

void
P4SimSwitchNetDevice::SetReceiveCallback(ReceiveCallback callback)
{
    m_rxCallback = callback;
}

void
P4SimSwitchNetDevice::SetPromiscReceiveCallback(PromiscReceiveCallback callback)
{
    m_promiscRxCallback = callback;
}

bool
P4SimSwitchNetDevice::SupportsSendFrom() const
{
    return true;
}

void
P4SimSwitchNetDevice::EnsurePortCapacity(uint32_t numPorts)
{
    if (numPorts <= m_egressPorts.size())
    {
        return;
    }

    const std::size_t oldSize = m_egressPorts.size();
    m_portDevices.resize(numPorts);
    m_egressPorts.resize(numPorts);
    for (std::size_t i = oldSize; i < m_egressPorts.size(); ++i)
    {
        m_egressPorts[i] = CreateObject<P4SimEgressPort>();
        m_egressPorts[i]->Bind(i, nullptr);
    }
}

} // namespace ns3
