#ifndef P4SIM_SWITCH_NET_DEVICE_H
#define P4SIM_SWITCH_NET_DEVICE_H

#include "p4sim-egress-port.h"
#include "p4sim-pipeline-stub.h"

#include "ns3/callback.h"
#include "ns3/ipv4-address.h"
#include "ns3/ipv6-address.h"
#include "ns3/mac48-address.h"
#include "ns3/net-device.h"

#include <vector>

namespace ns3
{

class P4SimSwitchNetDevice : public NetDevice
{
  public:
    static TypeId GetTypeId();

    P4SimSwitchNetDevice();

    void SetNumPorts(uint32_t numPorts);
    uint32_t GetNumPorts() const;

    bool AddPortDevice(Ptr<NetDevice> portDevice);
    void SetPipeline(Ptr<P4SimPipelineStub> pipeline);
    Ptr<P4SimPipelineStub> GetPipeline() const;

    bool SetEgressTrafficManager(uint32_t portIndex,
                                 Ptr<P4SimTrafficManagerAdapter> trafficManager);
    Ptr<P4SimEgressPort> GetEgressPort(uint32_t portIndex) const;

    bool InjectPacket(uint32_t ingressPort,
                      Ptr<Packet> packet,
                      uint16_t protocol,
                      const Address& source,
                      const Address& destination);

    void SetIfIndex(uint32_t index) override;
    uint32_t GetIfIndex() const override;
    Ptr<Channel> GetChannel() const override;
    void SetAddress(Address address) override;
    Address GetAddress() const override;
    bool SetMtu(uint16_t mtu) override;
    uint16_t GetMtu() const override;
    bool IsLinkUp() const override;
    void AddLinkChangeCallback(Callback<void> callback) override;
    bool IsBroadcast() const override;
    Address GetBroadcast() const override;
    bool IsMulticast() const override;
    Address GetMulticast(Ipv4Address multicastGroup) const override;
    Address GetMulticast(Ipv6Address multicastGroup) const override;
    bool IsPointToPoint() const override;
    bool IsBridge() const override;
    bool Send(Ptr<Packet> packet, const Address& destination, uint16_t protocolNumber) override;
    bool SendFrom(Ptr<Packet> packet,
                  const Address& source,
                  const Address& destination,
                  uint16_t protocolNumber) override;
    Ptr<Node> GetNode() const override;
    void SetNode(Ptr<Node> node) override;
    bool NeedsArp() const override;
    void SetReceiveCallback(ReceiveCallback callback) override;
    void SetPromiscReceiveCallback(PromiscReceiveCallback callback) override;
    bool SupportsSendFrom() const override;

  private:
    void ReceiveFromDevice(Ptr<NetDevice> incomingPort,
                           Ptr<const Packet> packet,
                           uint16_t protocol,
                           const Address& source,
                           const Address& destination,
                           PacketType packetType);
    bool RegisterPortHandlers();
    int32_t FindPortIndex(Ptr<NetDevice> portDevice) const;
    void EnsurePortCapacity(uint32_t numPorts);

    uint32_t m_ifIndex;
    uint16_t m_mtu;
    Address m_address;
    Ptr<Node> m_node;
    ReceiveCallback m_rxCallback;
    PromiscReceiveCallback m_promiscRxCallback;
    std::vector<Callback<void>> m_linkChangeCallbacks;
    std::size_t m_registeredPortCount;
    std::vector<Ptr<NetDevice>> m_portDevices;
    std::vector<Ptr<P4SimEgressPort>> m_egressPorts;
    Ptr<P4SimPipelineStub> m_pipeline;
};

} // namespace ns3

#endif // P4SIM_SWITCH_NET_DEVICE_H
