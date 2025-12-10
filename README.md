💊 Automated Medicine Dispenser Unit

An IoT-enabled medicine dispensing system designed to manage medication schedules automatically, reduce human errors, and send timely reminders for patients.

🚀 Project Overview

The Automated Medicine Dispenser is a smart device that automates the process of dispensing pills according to predefined schedules. It is ideal for elderly patients, chronic illness management, and hospital care. The system also sends alerts to users or caregivers when a dose is missed.

⭐ Key Features

Automated Pill Dispensing

Stepper motor rotates the pill container to release correct dosage

Supports multiple daily doses

Real-Time Scheduling

Web interface allows scheduling and modifications

Mobile notifications for upcoming doses

Alert System

Vibration alert when pills are dispensed

Notification through mobile or web app if a dose is missed

Data Logging

Tracks dispensing history

Stores user medication schedules in database

🛠 Technologies Used

Hardware: ESP32, Stepper Motor, Vibrating Motor

Software / Backend: Node.js, MySQL, Socket.io

Frontend: HTML, CSS, JavaScript

Database: MySQL

📦 Project Structure
/Medicine-Dispenser
│── /Firmware
│   └── dispenser_main.ino
│── /Web-UI
│   ├── index.html
│   ├── style.css
│   └── script.js
│── /Database
│   └── dispenser_schema.sql
│── README.md

⚙️ Setup Instructions
1️⃣ Hardware Assembly

Connect Stepper Motor to ESP32

Connect Vibrating Motor for alerts

Mount components inside dispenser housing

Ensure power supply stability

2️⃣ Firmware Upload

Open Arduino IDE

Install libraries:

Stepper

ESP32 WiFi

Socket.io client

Upload dispenser_main.ino to ESP32

3️⃣ Backend Setup

Install Node.js and MySQL

Import dispenser_schema.sql into MySQL database

Update database credentials in backend scripts

Run the Node.js server

4️⃣ Access Web Interface

Open browser and navigate to http://localhost:3000 (or your deployed server URL)

Create user accounts and set medication schedules

Monitor dispensing status in real-time

📊 Output / Workflow

User sets schedule via web app

ESP32 rotates stepper motor at scheduled times

Vibration alert signals the user

Notifications sent to mobile or web dashboard

History logged for reference

🎯 Use Cases

Elderly care at home

Hospitals and clinics

Medication management for chronic illnesses

Smart home healthcare integration

🧑‍💻 Your Contribution

Hardware assembly and wiring

Firmware development (ESP32 + Stepper motor control)

Backend development (Node.js + MySQL + Socket.io)

Web UI development

Notification and alert logic
