#include "p4sim-egress-port.h"

namespace ns3
{

NS_OBJECT_ENSURE_REGISTERED(P4SimEgressPort);

TypeId
P4SimEgressPort::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::P4SimEgressPort").SetParent<Object>().SetGroupName("Network").AddConstructor<P4SimEgressPort>();
    return tid;
}

P4SimEgressPort::P4SimEgressPort()
    : m_portIndex(0)
{
}

void
P4SimEgressPort::Bind(uint32_t portIndex, Ptr<NetDevice> device)
{
    m_portIndex = portIndex;
    m_device = device;
    if (m_trafficManager != nullptr)
    {
        m_trafficManager->Attach(device);
    }
}

uint32_t
P4SimEgressPort::GetPortIndex() const
{
    return m_portIndex;
}

Ptr<NetDevice>
P4SimEgressPort::GetDevice() const
{
    return m_device;
}

void
P4SimEgressPort::SetTrafficManager(Ptr<P4SimTrafficManagerAdapter> trafficManager)
{
    m_trafficManager = trafficManager;
    if (m_trafficManager != nullptr)
    {
        m_trafficManager->Attach(m_device);
    }
}

Ptr<P4SimTrafficManagerAdapter>
P4SimEgressPort::GetTrafficManager() const
{
    return m_trafficManager;
}

bool
P4SimEgressPort::Send(Ptr<P4SimPacketContext> context)
{
    return m_trafficManager != nullptr && m_trafficManager->Enqueue(context);
}

} // namespace ns3
