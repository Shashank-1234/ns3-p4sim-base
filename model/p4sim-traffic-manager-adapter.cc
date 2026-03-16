#include "p4sim-traffic-manager-adapter.h"

#include "ns3/simulator.h"

namespace ns3
{

NS_OBJECT_ENSURE_REGISTERED(P4SimTrafficManagerAdapter);

TypeId
P4SimTrafficManagerAdapter::GetTypeId()
{
    static TypeId tid = TypeId("ns3::P4SimTrafficManagerAdapter")
                            .SetParent<Object>()
                            .SetGroupName("Network")
                            .AddConstructor<P4SimTrafficManagerAdapter>();
    return tid;
}

P4SimTrafficManagerAdapter::P4SimTrafficManagerAdapter()
    : m_forwardToAttachedDevice(false)
{
}

void
P4SimTrafficManagerAdapter::Attach(Ptr<NetDevice> device)
{
    m_device = device;
}

Ptr<NetDevice>
P4SimTrafficManagerAdapter::GetAttachedDevice() const
{
    return m_device;
}

void
P4SimTrafficManagerAdapter::SetForwardToAttachedDevice(bool enable)
{
    m_forwardToAttachedDevice = enable;
}

bool
P4SimTrafficManagerAdapter::GetForwardToAttachedDevice() const
{
    return m_forwardToAttachedDevice;
}

bool
P4SimTrafficManagerAdapter::Enqueue(Ptr<P4SimPacketContext> context)
{
    if (context == nullptr)
    {
        return false;
    }

    context->enqueueTimestamp = Simulator::Now();
    m_lastEnqueuedContext = context;
    if (!m_forwardToAttachedDevice || m_device == nullptr)
    {
        return true;
    }
    return m_device->SendFrom(context->packet->Copy(),
                              context->source,
                              context->destination,
                              context->protocol);
}

Ptr<P4SimPacketContext>
P4SimTrafficManagerAdapter::GetLastEnqueuedContext() const
{
    return m_lastEnqueuedContext;
}

} // namespace ns3
