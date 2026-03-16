#include "p4sim-pipeline-stub.h"

namespace ns3
{

NS_OBJECT_ENSURE_REGISTERED(P4SimPipelineStub);

TypeId
P4SimPipelineStub::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::P4SimPipelineStub")
            .SetParent<Object>()
            .SetGroupName("Network")
            .AddConstructor<P4SimPipelineStub>();
    return tid;
}

P4SimPipelineStub::P4SimPipelineStub()
    : m_mode(DROP_ALL),
      m_fixedEgressPort(0)
{
}

void
P4SimPipelineStub::SetMode(Mode mode)
{
    m_mode = mode;
}

P4SimPipelineStub::Mode
P4SimPipelineStub::GetMode() const
{
    return m_mode;
}

void
P4SimPipelineStub::SetFixedEgressPort(uint32_t portIndex)
{
    m_fixedEgressPort = portIndex;
}

uint32_t
P4SimPipelineStub::GetFixedEgressPort() const
{
    return m_fixedEgressPort;
}

bool
P4SimPipelineStub::SelectEgressPort(Ptr<P4SimPacketContext> context, uint32_t numPorts) const
{
    if (context == nullptr || numPorts == 0)
    {
        return false;
    }

    switch (m_mode)
    {
    case LOOPBACK:
        context->egressPort = context->ingressPort;
        return context->egressPort < numPorts;
    case FIXED_EGRESS:
        context->egressPort = m_fixedEgressPort;
        return context->egressPort < numPorts;
    case DROP_ALL:
    default:
        return false;
    }
}

} // namespace ns3
