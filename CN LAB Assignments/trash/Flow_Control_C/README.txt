ASSIGNMENT 5 - FLOW CONTROL

Each directory contains a separate sender.c and receiver.c.
Use two Ubuntu terminals in the SAME directory for each experiment.
Terminal 1: gcc -Wall -Wextra receiver.c -o receiver
            ./receiver
Terminal 2: gcc -Wall -Wextra sender.c -o sender
            ./sender
Restart both for each new test. No -lm or extra libraries required.

Inputs, in order (press Enter after each):
01 Stop-and-Wait Noiseless: 3
   Expected: 3 frames, 3 transmissions.
02 Stop-and-Wait Noisy: 3, 2, 500
   Expected: frame 2 lost once, 4 transmissions.
03 Sliding Window Noiseless: 5, 4
   Expected: first four frames sent before reading ACKs, 5 transmissions.
04 Go-Back-N: 5, 2, 4, 500
   Expected: frame 4 lost, frame 5 discarded; resend 4 and 5; 7 transmissions.
05 Selective Repeat: 5, 2, 4, 500
   Expected: frame 4 lost, frame 5 buffered; resend only 4; 6 transmissions.

Number of frames: 1-100. Window: 1 through number of frames.
Loss: exact frame number, or 0 for no intentional loss.
Timeout: 100-10000 milliseconds (500 recommended for local demo).

Design: UDP on localhost (127.0.0.1), ports 9501-9505 respectively.
Sender first sends three integers (frame count, window, loss frame).
Each data datagram and each ACK contains one integer frame ID.
The receiver simulates a one-time data loss, not actual network corruption.
The programs implement the core flow control and retransmission algorithms
using loops and arrays, with standard C/POSIX functions for I/O, sockets and timers.
Go-Back-N uses a cumulative ACK and one timer for oldest outstanding frame.
Selective Repeat uses individual ACKs, receiver buffering and per-frame deadlines.
The noiseless versions do not simulate loss; unexpected timeouts are errors.
Frame IDs increase from 1 to N; no modulo sequence-number wraparound.
Native integer datagrams are intended for same-machine Ubuntu demonstration.
No separate artificial Tt/Tp or total-time calculations. Timeouts use a monotonic clock.
Initial configuration and final ACK are assumed to arrive reliably; only one data
frame is intentionally dropped. This is an educational simulation, not a full
production reliable-UDP transport implementation.
