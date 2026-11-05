# Hello-World-Cpp

C++ workspace configuration and operating systems laboratory projects.

## Laboratory: Process Creation and Communication Using Pipes

### Objective

The purpose of this laboratory is to develop a C++ program that finds all prime numbers between 1 and 10,000 using 10 child processes.

Each child process receives an interval of 1,000 numbers through a pipe, checks which numbers are prime, and sends the results back to the parent process. The parent process displays the results received from all child processes.

### Implementations

The project contains two implementations:

- **Linux/macOS:** Uses `fork()` to create child processes and `pipe()` for communication between the parent and child processes.
- **Windows:** Uses `CreateProcess()` to create child processes and `CreatePipe()` for communication.

### Project Structure

```text
Hello-World-Cpp/
│
├── Laborator_Procese/
│   ├── Linux/
│   │   └── prime.cpp
│   │
│   └── Windows/
│       └── prime.cpp
│
├── main.cpp
└── README.md
```

### Compilation and Execution

#### Linux / macOS

Compile:

```bash
g++ -std=c++17 -Wall -Wextra Laborator_Procese/Linux/prime.cpp -o Laborator_Procese/Linux/prime
```

Run:

```bash
./Laborator_Procese/Linux/prime
```

#### Windows

Compile:

```cmd
g++ -std=c++17 -Wall -Wextra Laborator_Procese\Windows\prime.cpp -o Laborator_Procese\Windows\prime.exe
```

Run:

```cmd
Laborator_Procese\Windows\prime.exe
```

### Results

Both implementations were successfully compiled and executed.

The program creates 10 child processes, checks all numbers from 1 to 10,000, and displays the prime numbers found by each process.

**Total number of prime numbers found: 1229.**
