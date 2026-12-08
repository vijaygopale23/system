ASSIGNMENT 6 - ERROR CONTROL (COMPUTER NETWORKS)
================================================

Two independent practicals, each with standalone sender.c and receiver.c.
No external headers, math library, or third-party dependencies are needed.
The programs use essential C input/output and POSIX socket functions.
Binary string handling, XOR division, powers of two, parity checks and
ASCII decoding are implemented manually.

UBUNTU: HOW TO RUN
------------------
Extract this ZIP and open two terminals in the same practical folder:
01_CRC or 02_Hamming_Code.

Terminal 1 (start first):
    gcc -std=c11 -Wall -Wextra receiver.c -o receiver
    ./receiver

Terminal 2:
    gcc -std=c11 -Wall -Wextra sender.c -o sender
    ./sender

Enter each value when requested. Receiver requires no input.
Each program exits after one datagram. Restart BOTH programs for each test.
The sender uses localhost (127.0.0.1); the receiver binds to localhost only.
If GCC is missing: sudo apt install build-essential

DEMONSTRATION INPUTS AND EXPECTED RESULTS
----------------------------------------
CRC (UDP port 9101):
  1. 1011001, 1101, n
     CRC 110; codeword 1011001110; receiver remainder 000; accepted (Y).
  2. 1011001, 1101, y, 1
     Transmitted 0011001110; receiver remainder 100; rejected.
  3. 01011001, 1101, n
     CRC 110; codeword 01011001110; receiver remainder 000; accepted (Y).

Hamming Code (UDP port 9102):
  1. 1011001, e, n
     11-bit codeword 10101001110; syndrome 0000; recovered 1011001 (Y).
  2. 01011001, e, y, 6
     12-bit codeword 010101001110; transmitted 010101101110;
     syndrome 0110; error position 6; recovered 01011001 (Y).
  3. 01011001, o, y, 6
     12-bit codeword 010111000101; transmitted 010111100101;
     syndrome 0110; error position 6; recovered 01011001 (Y).

Each practical includes Example_Output.txt, with captured sender and
receiver output for all three examples. Prompts for bit manipulation
appear after the valid codeword is generated.

BIT NUMBERING
-------------
CRC division prints zero-based indices from the left. Intentional CRC
bit manipulation uses positions 1..codeword length from the LEFT.
Hamming Code positions are 1..11 or 1..12 from the RIGHT. This matches
its parity positions and syndrome calculation.

WIRESHARK DEMONSTRATION
-----------------------
Capture on the Ubuntu loopback (lo) interface before running both programs.
Display filters:
    udp.port == 9101
    udp.port == 9102
The UDP payload contains a small application header and binary digits
represented as ASCII characters (not packed bits).
CRC payload: one byte data length, one byte generator length, generator
characters and codeword characters.
Hamming payload: one byte parity (0 even/1 odd), one byte codeword length,
codeword characters.

SCOPE AND LIMITATIONS
---------------------
The error is intentionally introduced into the application codeword before
UDP transmission, not by damaging the UDP packet on the wire. UDP itself
does not confirm delivery. Start the receiver first; if it is not running,
UDP send may succeed without actual delivery. Use Ctrl+C to stop a receiver
that is waiting for a datagram. For two-machine demos, adapt the destination
address and receiver bind address to your lab network.
CRC detects errors but does not locate or correct them in this implementation.
A zero remainder means no error detected, not a guarantee of perfect data.
Hamming (11,7)/(12,8) corrects one bit under the single-error assumption.
It is not extended Hamming (SECDED); multiple errors may be miscorrected.
The parity recheck does not establish that multiple errors never occurred.
The program accepts binary data of 7 or 8 bits. Standard ASCII is 0..127;
values outside that range are shown numerically rather than as ASCII letters.
CRC generator length is 2..32 bits, with first and last bits both 1.

TESTING
-------
All 4 files compiled with GCC -std=c11 -Wall -Wextra -Werror -pedantic.
Actual UDP loopback tests passed: 6 agreed examples, 40 randomized CRC
cases checked by independent polynomial arithmetic, 50 Hamming tests
covering every bit position and no-error cases for both lengths and parity
conventions, plus 2 invalid-input tests. Total: 98 test sessions.
