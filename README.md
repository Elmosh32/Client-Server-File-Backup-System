# Client-Server File Backup System

An academic learning project demonstrating TCP client-server communication, a Python client, a C++ server, binary file transfer and concurrent client handling.

The system allows clients to manage files stored on a remote server through a TCP connection.

## Features

The client supports the following operations:

- **Backup:** Upload files to the server.
- **List:** Retrieve a list of files associated with the client's ID.
- **Restore:** Download previously backed-up files from the server.
- **Delete:** Remove stored files from the server.

## Project Structure

```text
.
├── .gitignore
├── .vscode/
│   └── c_cpp_properties.json
├── project/
│   ├── client/
│   │   ├── client.py
│   │   ├── backup.info
│   │   ├── server.info
│   │   ├── mmn14.txt
│   │   └── mmn14check.txt
│   └── server/
│       ├── fileManager.cpp
│       ├── fileManager.hpp
│       ├── requestHandler.cpp
│       ├── requestHandler.hpp
│       ├── server.cpp
│       └── server.hpp
└── README.md
```

## Requirements

- Python 3.9 or newer.
- A C++17-compatible compiler (GCC/G++ or MinGW-w64 GCC).
- Boost libraries and headers (Boost.Asio).
- Visual Studio Code with the Microsoft C/C++ extension (recommended).

No third-party Python packages are required.

## Build and Run on Windows (VS Code + MSYS2)

The project uses Boost.Asio for TCP communication. On Windows, the server must also link against the Windows Sockets library (`ws2_32`).

### 1. Install MSYS2

1. Download and install MSYS2 from [https://www.msys2.org/](https://www.msys2.org/).
2. Open the **MSYS2 UCRT64** terminal.
3. Update the package database and installed packages:

```bash
pacman -Syu
```

If prompted to close the terminal, reopen MSYS2 UCRT64 and run the update command again.

### 2. Install the compiler and Boost

Run:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-boost
```

### 3. Configure the PATH

Add the following directory to the Windows `PATH` environment variable:

```text
C:\msys64\ucrt64\bin
```

### 4. Open the project in VS Code

1. Open Visual Studio Code.
2. Select **File → Open Folder**.
3. Open the repository root directory (the folder containing this README).
4. Open a terminal configured to use **MSYS2 UCRT64 Bash**.

The following commands use Bash syntax and should be executed from the repository root.

### 5. Compile the server

Create the build directory:

```bash
mkdir -p project/server/build
```

Compile the server:

```bash
g++ -std=c++17 -Wall -Wextra -pthread \
  project/server/server.cpp \
  project/server/requestHandler.cpp \
  project/server/fileManager.cpp \
  -o project/server/build/server.exe \
  -lws2_32
```

### 6. Start the server

In the first terminal:

```bash
cd project/server
./build/server.exe
```

The server should start listening on:

```text
127.0.0.1:50160
```

Keep the server running.

### 7. Start the client

Open a second terminal in VS Code:

```bash
cd project/client
python client.py
```

The client will connect to the server and execute its demonstration sequence.

## Build and Run on Linux

Install the following dependencies using your distribution's package manager:

- GCC/G++ with C++17 support.
- Boost development libraries and headers.
- Python 3.9 or newer.

From the repository root, create the build directory:

```bash
mkdir -p project/server/build
```

Compile the server:

```bash
g++ -std=c++17 -Wall -Wextra -pthread \
  project/server/server.cpp \
  project/server/requestHandler.cpp \
  project/server/fileManager.cpp \
  -o project/server/build/server
```

### Start the server

In terminal 1:

```bash
cd project/server
./build/server
```

### Start the client

In terminal 2:

```bash
cd project/client
python3 client.py
```

## Client Demonstration Sequence

The current `main()` function executes a predefined demonstration sequence:

1. Requests the server's file list.
2. Backs up the files specified in `backup.info`.
3. Requests the file list again.
4. Restores the first backed-up file.
5. Deletes that file from the server.
6. Attempts to restore the deleted file.

The initial empty-list request and the final restore attempt are intentionally included to demonstrate how the client and server handle missing files. The corresponding failure messages are expected behavior.

Restored files are saved in the client directory with the `restored_` prefix.

## Server Storage

The server stores uploaded files under:

```text
project/server/backup_storage/
```

Files are organized by client ID to separate each client's data.

This directory is generated automatically at runtime and is excluded from version control.

The client generates a local `client_id.info` file on its first run. This file is also excluded from version control.

## Configuration

The client reads the following configuration files from its working directory:

- `server.info` – contains the server address and port.
- `backup.info` – specifies the files selected for backup.

The default server address is:

```text
127.0.0.1:50160
```

By default, the client and server are expected to run on the same computer.

## Limitations and Security Considerations

This project is intended for academic learning and demonstration purposes. It is not a production-ready backup service.

Known limitations include:

- The server binds to localhost (`127.0.0.1`) and is configured for local demonstrations.
- No client authentication or authorization mechanism is implemented.
- File transfers are not encrypted and do not provide transport security.
- Retention policies and automated backup scheduling are not implemented.
- Recovery from interrupted or incomplete transfers is limited.
- Empty files and malformed or incomplete requests require additional handling.
- Further validation and error handling would be necessary before real-world deployment.

## Academic Context

This project was developed as part of an academic assignment and demonstrates practical concepts in:

- TCP client-server communication.
- C++ and Python interoperability.
- Binary file transfer.
- Concurrent client handling.
- File system operations.
- Basic network protocol design.