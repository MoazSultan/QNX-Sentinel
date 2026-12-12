\# QNX Sentinel



\*\*Smarter Monitoring. Safer Systems. Real-Time Intelligence.\*\*



QNX Sentinel is a diagnostic and monitoring tool written in C for \*\*QNX OS 8.0\*\*. It runs on a QNX target, reads system data using QNX-specific interfaces, raises alerts, and writes a health report.



Built for the \*\*QNX Global Hackathon 2026\*\* (Developer Tooling \& Host Tools).



\## Features



\- \*\*System information\*\*: OS name, node name, release, version, and machine type (`uname()`).

\- \*\*Memory monitoring\*\*: total, free, and used memory. Free memory comes from `stat("/proc")`; total RAM comes from the QNX system page.

\- \*\*CPU monitoring\*\*: system-wide CPU use from two samples taken one second apart.

\- \*\*Process monitoring\*\*: reads each process under `/proc/<pid>/ctl` with `devctl()` (`DCMD\_PROC\_INFO`, `DCMD\_PROC\_MAPDEBUG\_BASE`). Shows the top 10 by CPU.

\- \*\*Diagnostic alerts\*\*: memory above 80%, system CPU above 80%, any process above 50% CPU.

\- \*\*Health report\*\*: saved on the target at `/tmp/sentinel\_report.txt` with an overall status of `HEALTHY` or `WARNING`.



\## Architecture



```mermaid
flowchart TD
    A["Windows 11 host: QNX Momentics IDE 8.0 and QNX SDP 8.0"] -->|cross-compile with qcc| B["QNX Sentinel executable, x86-64"]
    A -->|mkqnximage vbox| VM
    B -->|run from Momentics| VM
    subgraph VM["QNX OS 8.0 virtual machine on VirtualBox"]
        direction TB
        M1["main: system info via uname"] --> M2["memory: /proc and syspage"] --> M3["processes: /proc/pid/ctl and devctl"] --> M4["report: health report file in /tmp"]
    end
```


\## Demo results (captured on QNX 8.0.0, x86\_64)



Healthy system:



<img src="https://raw.githubusercontent.com/MoazSultan/QNX-Sentinel/main/docs/proof-healthy.png" width="800" alt="Healthy system">


Two CPU-heavy processes started on purpose, triggering alerts:



<img src="https://raw.githubusercontent.com/MoazSultan/QNX-Sentinel/main/docs/proof-alert.png" width="800" alt="CPU alert">



\## Build and run



Tested with: Windows 11, QNX SDP 8.0, QNX Momentics IDE 8.0, VirtualBox 7.2.22.



1\. Install QNX SDP 8.0 and QNX Momentics IDE 8.0.

2\. Install VirtualBox and add its folder to the Windows `PATH` (so `VBoxManage --version` works).

3\. Create an SSH key: `ssh-keygen -t ed25519`.

4\. In Momentics: \*\*New → QNX Virtual Machine Target\*\*, platform \*\*VirtualBox\*\*, architecture \*\*x86\_64\*\*.

5\. Import this project, then build it (hammer icon).

6\. Select the VM target and click \*\*Run\*\*.



\## Known limitations



\- CPU values come from a 1-second sample, so a process can show slightly above 100%.

\- PID 1 (`procnto`) includes idle time, so it appears near 100% per core. It is excluded from the system CPU figure and from alerts.

\- The QNX documentation says the `/proc` interface is meant for debugging, not production monitoring.

\- Thresholds (80% memory, 80% CPU, 50% per process) are fixed in the source code.



\## Files



\- `src/QNX\_Sentinel.c`: main program and system information

\- `src/memory.c`: memory monitor

\- `src/processes.c`: CPU and process monitor

\- `src/report.c`: health report

