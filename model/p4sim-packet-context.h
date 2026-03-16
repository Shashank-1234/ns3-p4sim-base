#ifndef P4SIM_PACKET_CONTEXT_H
#define P4SIM_PACKET_CONTEXT_H

#include "ns3/address.h"
#include "ns3/nstime.h"
#include "ns3/object.h"
#include "ns3/packet.h"
#include "ns3/ptr.h"

namespace ns3
{

class P4SimPacketContext : public Object
{
  public:
    static TypeId GetTypeId();

    P4SimPacketContext();

    Ptr<Packet> packet;
    uint16_t protocol;
    Address source;
    Address destination;
    uint32_t ingressPort;
    uint32_t egressPort;
    Time ingressTimestamp;
    Time enqueueTimestamp;
};

} // namespace ns3

#endif // P4SIM_PACKET_CONTEXT_H
