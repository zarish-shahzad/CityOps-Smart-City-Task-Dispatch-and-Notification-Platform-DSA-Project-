# 🏙️ CityOps: Smart City Task, Dispatch and Notification Platform

> A C++ console and Raylib dashboard app that takes citizen requests, ranks them by urgency and sends the nearest free crew by the shortest road route.

![C++11](https://img.shields.io/badge/C%2B%2B-11-blue) ![GUI Raylib](https://img.shields.io/badge/GUI-Raylib-purple) ![Data Structures](https://img.shields.io/badge/DSA-Hand--written-orange) ![Platform Windows](https://img.shields.io/badge/Platform-Windows-lightgrey) ![Status](https://img.shields.io/badge/Status-Educational%20Project-yellow)

---

## 📖 Table of Contents

- [Problem Statement](#-problem-statement)
- [Solution](#-solution)
- [Key Features](#-key-features)
- [How Dispatch Works](#-how-dispatch-works)
- [Data Structures and Algorithms](#-data-structures-and-algorithms)
- [The City Model](#-the-city-model)
- [Tech Stack](#-tech-stack)
- [Getting Started](#-getting-started)
- [How to Use](#-how-to-use)
- [Project Structure](#-project-structure)
- [Limitations](#-limitations)
- [Future Improvements](#-future-improvements)
- [Author](#-author)

---

## 📌 Problem Statement

Cities receive a constant stream of complaints: burst pipes, power faults, damaged roads, uncollected waste and accidents. When they are handled only in the order they arrive, urgent problems wait behind minor ones, crews travel longer routes and citizens hear nothing back.

## 🚀 Solution

**CityOps** manages a request from start to finish. It registers the citizen, records and prioritises the request, finds the nearest free crew of the correct department with Dijkstra's algorithm, and notifies the citizen and the department.

## ✅ Key Features

| Module | What you can do |
|---|---|
| 👥 Citizen Registry | Register, search, update, delete and list citizens (A to Z) |
| 📝 Request Registry | Submit, search, list, re-prioritise and cancel requests |
| 🚒 Task Manager and Dispatch | Priority queue, dispatch, completion, emergencies and crew status |
| 🔔 Notification Center | Urgent-first alerts, mark as read, dismiss and city-wide broadcast |
| 🔁 Undo / Redo (GUI) | Reverse or repeat request, dispatch and road-blocking actions |
| 🗺️ Road Network | Add, block and reopen roads, find the shortest route |
| 🔗 Task Rules | "A must finish before B", with cycle prevention |
| 🚌 Public Transport | Four bus lines and fastest trip planning |
| 🏢 Department Hierarchy | Departments and teams with their task loads |
| 📊 Reports and Rankings | Sort by priority, deadline or zone and rank the busiest zones |
| 💾 Save / Load | Automatic and manual saving, plus a readable report |
| 🖥️ Graphical Dashboard | Clickable city map, live request board, alerts and controls |

## 🔄 How Dispatch Works

```mermaid
flowchart TD
    A[Citizen submits a request] --> B[Added to history and priority queue]
    B --> C[Take the highest-ranked pending task]
    C --> D{Earlier tasks finished?}
    D -- No --> H[Try the next task]
    D -- Yes --> E{Free crew can reach it?}
    E -- No --> H
    H --> C
    E -- Yes --> F[Assign nearest crew and notify]
    F --> G[Complete task and free the crew]
```

- **Ranking:** higher priority first, then the earlier deadline, then the lower request ID.
- **Emergencies:** created as *Critical* and dispatched immediately when an emergency crew is free and can reach the place.

## 🧠 Data Structures and Algorithms

| Structure / Algorithm | Used for | Why |
|---|---|---|
| Binary heap | Pending tasks, Dijkstra, alerts, top zones | Fast access to the most urgent item |
| Binary search tree | Citizen names, request IDs | Key search and in-order A to Z listing |
| Two stacks | Undo and redo | Last action is reversed first |
| Circular deque | Latest 12 notifications | Fixed memory, oldest is replaced |
| Doubly linked list | Request history | Read oldest or newest first |
| Adjacency-list graph | Roads, bus lines, task rules | Efficient for sparse networks |
| General tree | Department hierarchy | Any number of children |
| Dijkstra's algorithm | Routes and nearest crew | Shortest travel time |
| DFS / topological sort | Task rules | Detects cycles and orders work |
| Merge sort | Reports | O(n log n) sorting |

## 🌆 The City Model

- **16 places** on a 4 x 4 map: Hospital, Market, Stadium, University, Fire Station, City Hall, Bus Depot, Park, Water Plant, Old Town, Mall, Railway Station, Power House, Industrial, Riverside and Airport
- **5 departments:** Water, Electricity, Roads, Sanitation and Emergency
- **12 crews:** two each for Water, Electricity, Roads and Sanitation, plus two ambulances and two fire trucks
- **5 priority levels:** Low, Medium, High, Urgent and Critical
- **4 request states:** Pending, Assigned, Done and Cancelled

## 🧰 Tech Stack

| Layer | Technology |
|---|---|
| Language | C++11 |
| Graphical interface | Raylib |
| Console interface | Standard input and output |
| Persistence | Plain text files |
| Compiler | g++ (MSYS2 UCRT64) |

## 🏁 Getting Started

### 1. Install the compiler and raylib (PowerShell)

```powershell
winget install -e --id MSYS2.MSYS2
C:\msys64\usr\bin\bash.exe -lc "pacman -Syu --noconfirm"   # run twice
C:\msys64\usr\bin\bash.exe -lc "pacman -S --needed --noconfirm mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib"
[Environment]::SetEnvironmentVariable("Path", [Environment]::GetEnvironmentVariable("Path","User") + ";C:\msys64\ucrt64\bin", "User")
```

Close PowerShell, open it again and check with `g++ --version`.

### 2. Clone, compile and run

```powershell
git clone <your-repo-url>
cd <your-repo-folder>
g++ -std=c++11 -O2 CityOps.cpp -o CityOps -lraylib -lopengl32 -lgdi32 -lwinmm
.\CityOps.exe
```

### Console only (no raylib)

Change `#define USE_GUI` to `//#define USE_GUI` near the top of `CityOps.cpp`, then:

```powershell
g++ -std=c++11 -O2 CityOps.cpp -o CityOps
```

## 🎮 How to Use

1. The console menu opens first. Type a number and press Enter.
2. Choose **11** to open the graphical dashboard.
3. On the map, click a place, pick a department and priority, then press **Submit**.
4. Press **Dispatch** to send a crew, then select the request and press **Complete**.
5. Turn on **Road mode** and click two connected places to block or reopen their road.

Demo data loads on the first run. Delete `cityops_save.txt` to start again.

## 📁 Project Structure

```
CityOps/
├── CityOps.cpp          # Whole application (single file)
├── README.md            # This file
├── cityops_save.txt     # Auto-created saved data
└── cityops_report.txt   # Auto-created readable report
```

## 🚧 Limitations

- Fixed limits: 999 requests, 200 citizens and the latest 12 notifications
- The city has a fixed set of 16 places
- Undo/Redo is available only in the dashboard and is cleared when data is loaded
- Request search can take O(n), because sequential IDs make the tree a chain

## 🔮 Future Improvements

- Use an AVL tree for O(log n) request search
- Add logins for citizens, administrators and crews
- Replace text files with a database
- Build web and mobile interfaces with live tracking
- Support an editable city map and live traffic
- Extend Undo/Redo to citizens, new roads and task rules

## 👤 Author

**Zarish Shahzad** (B25F0172AI182), BS-AI Orange, PAF-IAST
Data Structures and Algorithms semester project, submitted to Mr. Muhammad Muddasar Yasin.
