# Thesis Networking Experiments

Dieses Repository enthält den Quellcode meiner Bachelorarbeit zum Thema  
**Vergleich von TCP, UDP und SteamNetworkingSockets (SNS) für Latenz, Throughput und Massendatenübertragung**.

## Inhalte
- Implementierung von Client-Server Systemen mit **TCP**, **UDP** und **SNS**
- Messungen zu:
  - Round Trip Time (RTT)
  - Flow Completion Time (FCT)
  - Throughput
  - Paketverlust und Retransmissions
- Simulation von Netzwerkeffekten mittels `tc` / `qdisc`

## Nutzung
1. Code kompilieren (z. B. mit CMake und g++)  
2. Server starten  
3. Client verbinden und Messungen durchführen  

## Hinweis
Der Code ist für Forschungs- und Lehrzwecke erstellt und wurde im Rahmen meiner Bachelorarbeit verwendet.  
