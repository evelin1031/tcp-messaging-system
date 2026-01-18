# TCP Messaging System

## Overview

This repository contains a **TCP-based messaging system**, developed as part of the
**Operating Systems and Networks** course.

The project consists in progressively building a **client–server network application**
in C, starting from a simple echo server and evolving into a **fully functional
multi-client messaging server**.

The final application allows multiple clients to:
- connect simultaneously to a TCP server,
- choose a unique alias,
- list connected users,
- send messages to other clients,
- receive messages asynchronously.

The project follows a step-by-step pedagogical approach, each file corresponding
to a specific stage of the development.

---

## Project Context

This project was developed during lab sessions and assignments for the course:
**“Systèmes d’exploitation et réseaux”** (EIDD – 1st year engineering).

The work focuses on:
- low-level **socket programming**,
- **concurrency and threads**,
- client management and synchronization,
- simple application-layer protocols,
- network debugging and testing.

---

## Project Goals

The main goals of this project are to:

- Understand TCP client–server communication
- Use sockets with IPv6 support
- Handle multiple clients concurrently using threads
- Design a simple text-based application protocol
- Manage shared data safely with mutexes
- Implement a basic messaging system
- Gain experience debugging network applications

---

## Repository Structure

```text
.
├── serverEcho.c            # Single-client TCP echo server
├── serverMulti.c           # Multi-client echo server using threads
├── serverCom.c             # Server with simple command handling
├── serverComList.c         # Server managing a list of connected clients
├── serverMess.c            # Final TCP messaging server
│
├── client.c                # TCP client (optional extension)
├── server_reverseDNS.c     # Server with reverse DNS resolution
│
├── projet-messagerie.pdf   # Project specification (French)
├── README.md               # Project documentation

```
Each server version builds upon the previous one, following the structure imposed
by the project specification.

---

## Features

Depending on the server version, the following features are implemented:

- TCP echo server
- Multi-client support using POSIX threads
- Command-based protocol:
    - echo
    - random
    - time
    - quit
- Client list management
- Messaging system with aliases:
    - alias
    - list
    - send
    - recv
- Reverse DNS resolution for client connections
- Graceful client disconnection handling


### Testing & Networking

The project was tested:
- locally using multiple terminal windows,
- over a local network,
- with different client tools (custom client, telnet, netcat).

Special care was taken to:
- handle partial reads/writes,
- manage client disconnections,
- avoid race conditions using mutexes.

---

## Project Goals

The file projet-messagerie.pdf contains the full project specification.

The document is written in French and describes:
- the expected architecture,
- the progressive exercises,
- the required functionalities.

---

## Authors

- Eve Lin
- Doha Bentaoussy

---

## License & Usage

This project is published for educational purposes.

You are allowed to:
- study the source code,
- reuse it as learning material,
- adapt it for personal, non-graded projects.

You are not allowed to:
- submit this work as your own in an academic context,
- reuse it for graded assignments without authorization.

Academic integrity must be respected at all times.
