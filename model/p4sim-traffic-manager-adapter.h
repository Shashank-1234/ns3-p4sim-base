#ifndef P4SIM_TRAFFIC_MANAGER_ADAPTER_H
#define P4SIM_TRAFFIC_MANAGER_ADAPTER_H

#include "p4sim-packet-context.h"

#include "ns3/net-device.h"
#include "ns3/object.h"

namespace ns3
{

class P4SimTrafficManagerAdapter : public Object
{
  public:
    static TypeId GetTypeId();

    P4SimTrafficManagerAdapter();

    void Attach(Ptr<NetDevice> device);
    Ptr<NetDevice> GetAttachedDevice() const;

    void SetForwardToAttachedDevice(bool enable);
    bool GetForwardToAttachedDevice() const;

    virtual bool Enqueue(Ptr<P4SimPacketContext> context);
    Ptr<P4SimPacketContext> GetLastEnqueuedContext() const;

  private:
    Ptr<NetDevice> m_device;
    Ptr<P4SimPacketContext> m_lastEnqueuedContext;
    bool m_forwardToAttachedDevice;
};

} // namespace ns3

#endif // P4SIM_TRAFFIC_MANAGER_ADAPTER_H
