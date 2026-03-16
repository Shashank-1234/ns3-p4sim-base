#ifndef P4SIM_PIPELINE_STUB_H
#define P4SIM_PIPELINE_STUB_H

#include "p4sim-packet-context.h"

#include "ns3/object.h"

namespace ns3
{

class P4SimPipelineStub : public Object
{
  public:
    enum Mode
    {
        LOOPBACK,
        FIXED_EGRESS,
        DROP_ALL
    };

    static TypeId GetTypeId();

    P4SimPipelineStub();

    void SetMode(Mode mode);
    Mode GetMode() const;

    void SetFixedEgressPort(uint32_t portIndex);
    uint32_t GetFixedEgressPort() const;

    bool SelectEgressPort(Ptr<P4SimPacketContext> context, uint32_t numPorts) const;

  private:
    Mode m_mode;
    uint32_t m_fixedEgressPort;
};

} // namespace ns3

#endif // P4SIM_PIPELINE_STUB_H
