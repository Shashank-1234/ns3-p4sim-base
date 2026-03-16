#include "ns3/p4sim-switch-net-device.h"
#include "ns3/test.h"

namespace ns3
{

class P4SimSwitchSmokeTestCase : public TestCase
{
  public:
    P4SimSwitchSmokeTestCase()
        : TestCase("Switch skeleton records per-port egress selection")
    {
    }

  private:
    void DoRun() override
    {
        Ptr<P4SimSwitchNetDevice> sw = CreateObject<P4SimSwitchNetDevice>();
        sw->SetNumPorts(4);
        NS_TEST_ASSERT_MSG_EQ(sw->GetNumPorts(), 4u, "Switch should allocate the requested number of ports");

        Ptr<P4SimPipelineStub> pipeline = CreateObject<P4SimPipelineStub>();
        pipeline->SetMode(P4SimPipelineStub::FIXED_EGRESS);
        pipeline->SetFixedEgressPort(3);
        sw->SetPipeline(pipeline);

        Ptr<P4SimTrafficManagerAdapter> tm0 = CreateObject<P4SimTrafficManagerAdapter>();
        Ptr<P4SimTrafficManagerAdapter> tm3 = CreateObject<P4SimTrafficManagerAdapter>();
        NS_TEST_ASSERT_MSG_EQ(sw->SetEgressTrafficManager(0, tm0), true, "Port 0 should exist");
        NS_TEST_ASSERT_MSG_EQ(sw->SetEgressTrafficManager(3, tm3), true, "Port 3 should exist");

        const bool accepted =
            sw->InjectPacket(0,
                             Create<Packet>(64),
                             0x0800,
                             Mac48Address("00:00:00:00:00:01"),
                             Mac48Address("00:00:00:00:00:02"));

        NS_TEST_ASSERT_MSG_EQ(accepted, true, "Synthetic packet should reach the selected egress");
        NS_TEST_ASSERT_MSG_NE(tm3->GetLastEnqueuedContext(), nullptr, "Context should be recorded");
        NS_TEST_ASSERT_MSG_EQ(tm3->GetLastEnqueuedContext()->egressPort,
                              3u,
                              "Pipeline should choose the fixed egress port");
        NS_TEST_ASSERT_MSG_EQ(sw->GetEgressPort(0)->GetTrafficManager(),
                              tm0,
                              "Port 0 should retain its attached traffic manager");
        NS_TEST_ASSERT_MSG_EQ(sw->GetEgressPort(3)->GetTrafficManager(),
                              tm3,
                              "Port 3 should retain its attached traffic manager");
    }
};

class P4SimSwitchSmokeTestSuite : public TestSuite
{
  public:
    P4SimSwitchSmokeTestSuite()
        : TestSuite("p4sim-switch-smoke", Type::UNIT)
    {
        AddTestCase(new P4SimSwitchSmokeTestCase, TestCase::Duration::QUICK);
    }
};

static P4SimSwitchSmokeTestSuite g_p4SimSwitchSmokeTestSuite;

} // namespace ns3
