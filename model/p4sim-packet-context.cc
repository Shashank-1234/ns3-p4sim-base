#include "p4sim-packet-context.h"

namespace ns3
{

NS_OBJECT_ENSURE_REGISTERED(P4SimPacketContext);

TypeId
P4SimPacketContext::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::P4SimPacketContext")
            .SetParent<Object>()
            .SetGroupName("Network")
            .AddConstructor<P4SimPacketContext>();
    return tid;
}

P4SimPacketContext::P4SimPacketContext()
    : protocol(0),
      ingressPort(0),
      egressPort(0)
{
}

} // namespace ns3
