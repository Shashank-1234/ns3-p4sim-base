#include "ns3/csma-module.h"
#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/p4sim-switch-net-device.h"

#include <vector>

using namespace ns3;

int
main(int argc, char* argv[])
{
    uint32_t numPorts = 2;
    uint32_t fixedEgressPort = 1;
    std::string pipelineMode = "fixed";

    CommandLine cmd(__FILE__);
    cmd.AddValue("numPorts",
                 "Number of logical switch ports to allocate. The example binds two external CSMA"
                 " port devices and leaves any additional logical ports unbound.",
                 numPorts);
    cmd.AddValue("fixedEgressPort",
                 "Egress port used when pipelineMode=fixed.",
                 fixedEgressPort);
    cmd.AddValue("pipelineMode",
                 "Pipeline mode: fixed, loopback, or drop.",
                 pipelineMode);
    cmd.Parse(argc, argv);

    NS_ABORT_MSG_IF(numPorts < 2, "dummy-switch-basic requires numPorts >= 2");
    NS_ABORT_MSG_IF(pipelineMode != "fixed" && pipelineMode != "loopback" && pipelineMode != "drop",
                    "pipelineMode must be one of: fixed, loopback, drop");
    NS_ABORT_MSG_IF(pipelineMode == "fixed" && fixedEgressPort >= numPorts,
                    "fixedEgressPort must be smaller than numPorts");

    NodeContainer terminals;
    terminals.Create(2);
    NodeContainer switchNode;
    switchNode.Create(1);

    CsmaHelper csma;
    csma.SetChannelAttribute("DataRate", DataRateValue(DataRate("100Mbps")));
    csma.SetChannelAttribute("Delay", TimeValue(MicroSeconds(10)));

    NetDeviceContainer link0 = csma.Install(NodeContainer(terminals.Get(0), switchNode.Get(0)));
    NetDeviceContainer link1 = csma.Install(NodeContainer(terminals.Get(1), switchNode.Get(0)));

    Ptr<P4SimSwitchNetDevice> sw = CreateObject<P4SimSwitchNetDevice>();
    switchNode.Get(0)->AddDevice(sw);
    sw->SetNumPorts(numPorts);
    sw->AddPortDevice(link0.Get(1));
    sw->AddPortDevice(link1.Get(1));

    Ptr<P4SimPipelineStub> pipeline = CreateObject<P4SimPipelineStub>();
    if (pipelineMode == "loopback")
    {
        pipeline->SetMode(P4SimPipelineStub::LOOPBACK);
    }
    else if (pipelineMode == "drop")
    {
        pipeline->SetMode(P4SimPipelineStub::DROP_ALL);
    }
    else
    {
        pipeline->SetMode(P4SimPipelineStub::FIXED_EGRESS);
        pipeline->SetFixedEgressPort(fixedEgressPort);
    }
    sw->SetPipeline(pipeline);

    std::vector<Ptr<P4SimTrafficManagerAdapter>> trafficManagers(numPorts);
    for (uint32_t i = 0; i < numPorts; ++i)
    {
        trafficManagers[i] = CreateObject<P4SimTrafficManagerAdapter>();
        sw->SetEgressTrafficManager(i, trafficManagers[i]);
    }
    if (pipelineMode == "fixed" && fixedEgressPort < 2)
    {
        trafficManagers[fixedEgressPort]->SetForwardToAttachedDevice(true);
    }
    else if (pipelineMode == "loopback")
    {
        trafficManagers[0]->SetForwardToAttachedDevice(true);
    }

    Simulator::Schedule(MilliSeconds(1),
                        &NetDevice::Send,
                        link0.Get(0),
                        Create<Packet>(64),
                        link1.Get(0)->GetAddress(),
                        static_cast<uint16_t>(0x0800));

    Simulator::Stop(MilliSeconds(2));
    Simulator::Run();
    Ptr<P4SimPacketContext> observedContext;
    for (const auto& trafficManager : trafficManagers)
    {
        if (trafficManager->GetLastEnqueuedContext() != nullptr)
        {
            observedContext = trafficManager->GetLastEnqueuedContext();
            break;
        }
    }
    const bool accepted = observedContext != nullptr;

    std::cout << "accepted=" << accepted << std::endl;
    std::cout << "ports=" << sw->GetNumPorts() << std::endl;
    std::cout << "pipeline-mode=" << pipelineMode << std::endl;
    if (observedContext != nullptr)
    {
        std::cout << "selected-egress=" << observedContext->egressPort << std::endl;
        Ptr<NetDevice> boundDevice = sw->GetEgressPort(observedContext->egressPort)->GetDevice();
        std::cout << "bound-port-type="
                  << (boundDevice != nullptr ? boundDevice->GetInstanceTypeId().GetName()
                                             : std::string("unbound"))
                  << std::endl;
    }
    Simulator::Destroy();

    return 0;
}
