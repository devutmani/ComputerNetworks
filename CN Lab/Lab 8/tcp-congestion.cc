
#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/error-model.h"
#include <fstream>

using namespace ns3;

std::ofstream cwndFile;

// Called whenever TCP's congestion window changes
void CwndChange(uint32_t oldCwnd, uint32_t newCwnd)
{
    cwndFile << Simulator::Now().GetSeconds() << "\t" << newCwnd << std::endl;
}

// Connect to the TCP socket's congestion-window trace
void ConnectCwndTrace()
{
    Config::ConnectWithoutContext(
        "/NodeList/0/$ns3::TcpL4Protocol/SocketList/0/CongestionWindow",
        MakeCallback(&CwndChange));
}

int main(int argc, char *argv[])
{
    // Use TCP NewReno for this demonstration
    Config::SetDefault("ns3::TcpL4Protocol::SocketType",
                       TypeIdValue(TypeId::LookupByName("ns3::TcpNewReno")));

    // Create sender and receiver
    NodeContainer nodes;
    nodes.Create(2);

    // Configure the network link
    PointToPointHelper link;
    link.SetDeviceAttribute("DataRate", StringValue("5Mbps"));
    link.SetChannelAttribute("Delay", StringValue("10ms"));
    NetDeviceContainer devices = link.Install(nodes);

    // Introduce random packet errors at the receiver
    Ptr<RateErrorModel> errorModel = CreateObject<RateErrorModel>();
    errorModel->SetAttribute("ErrorUnit", StringValue("ERROR_UNIT_PACKET"));
    errorModel->SetAttribute("ErrorRate", DoubleValue(0.001));
    devices.Get(1)->SetAttribute("ReceiveErrorModel", PointerValue(errorModel));

    // Install the Internet stack and assign IP addresses
    InternetStackHelper internet;
    internet.Install(nodes);

    Ipv4AddressHelper address;
    address.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer interfaces = address.Assign(devices);

    // Create the TCP receiver
    uint16_t port = 50000;
    PacketSinkHelper sink("ns3::TcpSocketFactory",
                          InetSocketAddress(Ipv4Address::GetAny(), port));
    ApplicationContainer receiver = sink.Install(nodes.Get(1));
    receiver.Start(Seconds(0.0));
    receiver.Stop(Seconds(20.0));

    // Generate continuous TCP traffic
    BulkSendHelper source("ns3::TcpSocketFactory",
                          InetSocketAddress(interfaces.GetAddress(1), port));
    source.SetAttribute("MaxBytes", UintegerValue(0));
    ApplicationContainer sender = source.Install(nodes.Get(0));
    sender.Start(Seconds(1.0));
    sender.Stop(Seconds(19.0));

    // Save time and congestion-window values
    cwndFile.open("cwnd.dat");
    if (!cwndFile.is_open())
    {
        NS_FATAL_ERROR("Cannot open cwnd.dat");
    }

    // The sender socket is created when its application starts
    Simulator::Schedule(Seconds(1.001), &ConnectCwndTrace);

    Simulator::Stop(Seconds(20.0));
    Simulator::Run();
    Simulator::Destroy();

    cwndFile.close();
    return 0;
}
