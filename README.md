# VoiceOS

**VoiceOS** is an open-source AI voice assistant that transforms an ESP32 into a smart voice interface for controlling a computer through natural language.

The system streams audio from an ESP32 to a FastAPI backend, where speech is transcribed, interpreted by an AI agent, and executed through a desktop agent. Users can launch applications, manage files, automate workflows, search the web, interact with documents, and control their computer using voice commands.

## Features

* 🎤 Real-time voice streaming from ESP32
* 🧠 AI agent capable of reasoning and tool execution
* 💻 Desktop automation (applications, files, terminal, browser, system controls)
* ⚡ FastAPI backend with WebSocket communication
* 🗣️ Speech-to-Text and Text-to-Speech pipeline
* 🔌 Modular tool system for extending capabilities
* 🧩 Designed for future integration with IoT devices, RAG, and multimodal AI

## Tech Stack

* **Embedded:** ESP32
* **Backend:** FastAPI, Python
* **Communication:** WebSocket
* **AI:** LLM Agent, Speech-to-Text, Text-to-Speech
* **Desktop Agent:** Python
* **Architecture:** Modular, event-driven

> **VoiceOS** aims to bridge embedded systems and AI agents, creating a seamless voice-controlled computing experience.
