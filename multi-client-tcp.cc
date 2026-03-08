#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("MultiClientTCP");

/* Trace function when server receives data */

void RxTrace(Ptr<const Packet> packet,const Address &from)
{
    NS_LOG_UNCOND("Server received "
    << packet->GetSize()
    << " bytes from "
    << InetSocketAddress::ConvertFrom(from).GetIpv4()
    << " at "
    << Simulator::Now().GetSeconds()
    << "s");
}

int main()
{
    NodeContainer nodes;
    nodes.Create(4);

    // Node0 = Server
    // Node1 = Client A
    // Node2 = Client B
    // Node3 = Client C

    PointToPointHelper p2p;
    p2p.SetDeviceAttribute("DataRate",StringValue("5Mbps"));
    p2p.SetChannelAttribute("Delay",StringValue("2ms"));

    NetDeviceContainer d1=p2p.Install(nodes.Get(1),nodes.Get(0));
    NetDeviceContainer d2=p2p.Install(nodes.Get(2),nodes.Get(0));
    NetDeviceContainer d3=p2p.Install(nodes.Get(3),nodes.Get(0));

    InternetStackHelper stack;
    stack.Install(nodes);

    Ipv4AddressHelper ip;

    ip.SetBase("10.1.1.0","255.255.255.0");
    Ipv4InterfaceContainer i1=ip.Assign(d1);

    ip.SetBase("10.2.1.0","255.255.255.0");
    Ipv4InterfaceContainer i2=ip.Assign(d2);

    ip.SetBase("10.3.1.0","255.255.255.0");
    Ipv4InterfaceContainer i3=ip.Assign(d3);

    uint16_t port=9000;

    /* SERVER */

    PacketSinkHelper sinkHelper(
    "ns3::TcpSocketFactory",
    InetSocketAddress(Ipv4Address::GetAny(),port));

    ApplicationContainer serverApp=sinkHelper.Install(nodes.Get(0));

    serverApp.Start(Seconds(1.0));
    serverApp.Stop(Seconds(15.0));

    Ptr<PacketSink> sink=DynamicCast<PacketSink>(serverApp.Get(0));

    sink->TraceConnectWithoutContext("Rx",MakeCallback(&RxTrace));

    /* CLIENT A */

    BulkSendHelper clientA(
    "ns3::TcpSocketFactory",
    InetSocketAddress(i1.GetAddress(1),port));

    clientA.SetAttribute("MaxBytes",UintegerValue(1024));
    clientA.SetAttribute("SendSize",UintegerValue(512));

    ApplicationContainer appA=clientA.Install(nodes.Get(1));

    appA.Start(Seconds(2.0));
    appA.Stop(Seconds(15.0));

    /* CLIENT B */

    BulkSendHelper clientB(
    "ns3::TcpSocketFactory",
    InetSocketAddress(i2.GetAddress(1),port));

    clientB.SetAttribute("MaxBytes",UintegerValue(1024));
    clientB.SetAttribute("SendSize",UintegerValue(512));

    ApplicationContainer appB=clientB.Install(nodes.Get(2));

    appB.Start(Seconds(3.0));
    appB.Stop(Seconds(15.0));

    /* CLIENT C */

    BulkSendHelper clientC(
    "ns3::TcpSocketFactory",
    InetSocketAddress(i3.GetAddress(1),port));

    clientC.SetAttribute("MaxBytes",UintegerValue(1024));
    clientC.SetAttribute("SendSize",UintegerValue(512));

    ApplicationContainer appC=clientC.Install(nodes.Get(3));

    appC.Start(Seconds(4.0));
    appC.Stop(Seconds(15.0));

    Simulator::Run();
    Simulator::Destroy();

    return 0;
}
