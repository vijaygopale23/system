ASSIGNMENT 5 — FLOW CONTROL (C / Ubuntu)
=======================================

Each of the five folders contains a standalone sender.c and receiver.c,
plus Example_Output.txt captured from an actual successful run.
No external headers, math library or other dependencies are required.

HOW TO RUN
----------
1. Extract Assignment_5_Flow_Control.zip.
2. Open two Ubuntu terminals in the same protocol folder.
3. Terminal 1: gcc -std=c11 -Wall -Wextra receiver.c -o receiver
               ./receiver
4. Terminal 2: gcc -std=c11 -Wall -Wextra sender.c -o sender
               ./sender
5. Enter the inputs below (press Enter after each value).
6. Restart both executables for each new experiment.

If gcc is missing: sudo apt install build-essential
If bind reports Address already in use, stop the previous receiver or
change PORT to the same unused value in both source files and recompile.

TESTED EXAMPLES
---------------
Protocol                          Inputs                  Sends  Time(ms)
01 Stop-and-Wait Noiseless         5 1 2                   5      25
02 Stop-and-Wait Noisy             5 1 2 6 1 3             6      32
03 Sliding Window Noiseless        5 1 2 3 3               5      11
04 Go-Back-N                       5 1 2 3 3 6 1 3         8      19
05 Selective Repeat                5 1 2 3 3 6 1 3         6      14

Input order:
- All: packet count, Tt (ms), Tp (ms).
- Sliding Window / GBN / SR: then window size, sequence bits.
- Noisy Stop-and-Wait / GBN / SR: then timeout (ms), number of lost
  packets, followed by the unique packet numbers to lose once.
- Choose zero lost packets for a no-loss ARQ example.
- Receiver needs no manual inputs.

IMPLEMENTATION NOTES
--------------------
* Real local UDP datagrams on 127.0.0.1, ports 9001 through 9005.
  UDP connect() selects the peer; it is not a TCP handshake.
* Transmission and propagation times are simulated using a logical clock.
  The program does not wait for those durations in real time. It schedules
  ACK arrivals and retransmission deadlines as discrete events.
* The receiver returns a simulation-only status message for an intentionally
  dropped frame (or an unacknowledged frame). This is NOT an ARQ ACK. It
  lets the sender's logical clock advance without wall-clock waiting.
* ACK transmission and processing time are assumed negligible. RTT here
  means the propagation-only round trip, 2*Tp. Timeout is greater than 2*Tp.
* Stop-and-Wait alternates sequence numbers 0 and 1. Sliding Window,
  GBN and SR wrap sequence numbers modulo 2^m. Absolute packet IDs are
  used for logs, loss selection and arrays; ACK/window decisions use seq.
* GBN uses cumulative ACKs and one timer for the oldest outstanding frame;
  an advancing ACK restarts that timer. SR uses individual ACKs, buffering
  and per-frame deadlines. If a frame is already being transmitted when
  a deadline expires, the link finishes it before retransmitting.
* Losses are intentional first-attempt data losses, not ACK losses or
  actual corruption. Actual socket failures are reported as errors.
* Up to 100 original packets, sequence bits 1-8. GBN/noiseless window
  <= 2^m-1; SR window <= 2^(m-1). Invalid input exits with an explanation;
  restart sender to try again. Each receiver handles a single session.
* Algorithms use basic C arithmetic, loops and arrays. Essential standard
  I/O and POSIX socket/poll functions are retained. No pow, log2, ceil,
  floor, strlen, strcpy, memset, or additional libraries.
* Native C structs are used for a same-machine teaching demonstration.
  No production reliable UDP guarantees, no simulation of ACK loss,
  random network loss, reordering, or unbounded delayed duplicates.
* Wireshark: capture on lo; filter udp.port == 9001 (or 9002-9005).
  Captured wall-clock timestamps and simulation timestamps will differ.

VERIFICATION
------------
All ten C files compiled with -std=c11 -Wall -Wextra -Werror.
All five examples matched the agreed times and transmission counts.
Five extra sequence-wraparound tests, 100 randomized valid cases,
and three 100-packet all-first-attempt-loss cases completed successfully.
