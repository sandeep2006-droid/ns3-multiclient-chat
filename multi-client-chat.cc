#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include <vector>
#include <sstream>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("MultiClientCalc");

/* ---------------- SERVER APPLICATION ---------------- */

class ServerApp : public Application
{
public:
    ServerApp() : m_socket(0), m_port(9000) {}

    void Setup(uint16_t port)
    {
        m_port = port;
    }

private:

    virtual void StartApplication()
    {
        m_socket = Socket::CreateSocket(GetNode(), UdpSocketFactory::GetTypeId());

        m_socket->Bind(InetSocketAddress(Ipv4Address::GetAny(), m_port));

        m_socket->SetRecvCallback(MakeCallback(&ServerApp::HandleRead, this));
    }

    void HandleRead(Ptr<Socket> socket)
    {
        Ptr<Packet> packet;
        Address from;

        while ((packet = socket->RecvFrom(from)))
        {
            std::vector<uint8_t> buf(packet->GetSize());
            packet->CopyData(buf.data(), packet->GetSize());

            std::string data((char*)buf.data(), packet->GetSize());

            std::stringstream ss(data);

            int a, b;
            ss >> a >> b;

            int result = a + b;

            std::stringstream reply;
            reply << "Result = " << result;

            std::string response = reply.str();

            NS_LOG_UNCOND("Server received numbers: "
            << a << " and " << b
            << " from "
            << InetSocketAddress::ConvertFrom(from).GetIpv4());

            Ptr<Packet> responsePkt =
            Create<Packet>((uint8_t*)response.c_str(), response.length());

            socket->SendTo(responsePkt, 0, from);
        }
    }

    Ptr<Socket> m_socket;
    uint16_t m_port;
};


/* ---------------- CLIENT APPLICATION ---------------- */

class ClientApp : public Application
{
public:

    ClientApp() : m_socket(0) {}

    void Setup(Address address, Time interval, std::string name, int x, int y)
    {
        m_peer = address;
        m_interval = interval;
        m_name = name;
        a = x;
        b = y;
    }

private:

    virtual void StartApplication()
    {
        m_socket = Socket::CreateSocket(GetNode(), UdpSocketFactory::GetTypeId());

        m_socket->Connect(m_peer);

        m_socket->SetRecvCallback(MakeCallback(&ClientApp::HandleResponse, this));

        SendPacket();
    }

    void SendPacket()
    {
        std::stringstream msg;
        msg << a << " " << b;

        std::string data = msg.str();

        Ptr<Packet> packet =
        Create<Packet>((uint8_t*)data.c_str(), data.length());

        m_socket->Send(packet);

        Simulator::Schedule(m_interval,
        &ClientApp::SendPacket, this);
    }

    void HandleResponse(Ptr<Socket> socket)
    {
        Ptr<Packet> packet = socket->Recv();

        std::vector<uint8_t> buf(packet->GetSize());
        packet->CopyData(buf.data(), packet->GetSize());

        std::string data((char*)buf.data(), packet->GetSize());

        NS_LOG_UNCOND("[" << m_name << "] Server Response -> " << data);
    }

    Ptr<Socket> m_socket;
    Address m_peer;
    Time m_interval;
    std::string m_name;

    int a, b;
};


/* ---------------- MAIN FUNCTION ---------------- */

int main()
{

    NodeContainer nodes;
    nodes.Create(4);

    // Node0 = Server
    // Node1 = Client A
    // Node2 = Client B
    // Node3 = Client C


    PointToPointHelper p2p;

    p2p.SetDeviceAttribute("DataRate", StringValue("5Mbps"));
    p2p.SetChannelAttribute("Delay", StringValue("2ms"));


    NetDeviceContainer d1 = p2p.Install(nodes.Get(1), nodes.Get(0));
    NetDeviceContainer d2 = p2p.Install(nodes.Get(2), nodes.Get(0));
    NetDeviceContainer d3 = p2p.Install(nodes.Get(3), nodes.Get(0));


    InternetStackHelper stack;
    stack.Install(nodes);


    Ipv4AddressHelper ip;

    ip.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer i1 = ip.Assign(d1);

    ip.SetBase("10.2.1.0", "255.255.255.0");
    Ipv4InterfaceContainer i2 = ip.Assign(d2);

    ip.SetBase("10.3.1.0", "255.255.255.0");
    Ipv4InterfaceContainer i3 = ip.Assign(d3);


    /* SERVER */

    Ptr<ServerApp> server = CreateObject<ServerApp>();
    server->Setup(9000);

    nodes.Get(0)->AddApplication(server);

    server->SetStartTime(Seconds(1.0));
    server->SetStopTime(Seconds(15.0));


    /* CLIENT A */

    Ptr<ClientApp> clientA = CreateObject<ClientApp>();

    clientA->Setup(
        InetSocketAddress(i1.GetAddress(1),9000),
        Seconds(3.0),
        "CLIENT_A",
        5, 3);

    nodes.Get(1)->AddApplication(clientA);

    clientA->SetStartTime(Seconds(2.0));
    clientA->SetStopTime(Seconds(15.0));


    /* CLIENT B */

    Ptr<ClientApp> clientB = CreateObject<ClientApp>();

    clientB->Setup(
        InetSocketAddress(i2.GetAddress(1),9000),
        Seconds(5.0),
        "CLIENT_B",
        7, 2);

    nodes.Get(2)->AddApplication(clientB);

    clientB->SetStartTime(Seconds(2.0));
    clientB->SetStopTime(Seconds(15.0));


    /* CLIENT C */

    Ptr<ClientApp> clientC = CreateObject<ClientApp>();

    clientC->Setup(
        InetSocketAddress(i3.GetAddress(1),9000),
        Seconds(4.0),
        "CLIENT_C",
        10, 4);

    nodes.Get(3)->AddApplication(clientC);

    clientC->SetStartTime(Seconds(2.0));
    clientC->SetStopTime(Seconds(15.0));


    Simulator::Stop(Seconds(15.0));

    Simulator::Run();

    Simulator::Destroy();

    return 0;
}
