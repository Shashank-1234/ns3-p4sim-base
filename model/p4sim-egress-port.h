#ifndef P4SIM_EGRESS_PORT_H
#define P4SIM_EGRESS_PORT_H

#include "p4sim-packet-context.h"
#include "p4sim-traffic-manager-adapter.h"

#include "ns3/net-device.h"
#include "ns3/object.h"

namespace ns3
{

class P4SimEgressPort : public Object
{
  public:
    static TypeId GetTypeId();

    P4SimEgressPort();

    void Bind(uint32_t portIndex, Ptr<NetDevice> device);

    uint32_t GetPortIndex() const;
    Ptr<NetDevice> GetDevice() const;

    void SetTrafficManager(Ptr<P4SimTrafficManagerAdapter> trafficManager);
    Ptr<P4SimTrafficManagerAdapter> GetTrafficManager() const;

    bool Send(Ptr<P4SimPacketContext> context);

  private:
    uint32_t m_portIndex;
    Ptr<NetDevice> m_device;
    Ptr<P4SimTrafficManagerAdapter> m_trafficManager;
};

} // namespace ns3

#endif // P4SIM_EGRESS_PORT_H
