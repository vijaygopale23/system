ASSIGNMENT 8 - TCP FILE TRANSFER (Ubuntu/Linux)

Files: sender.c, receiver.c, sample.txt, audio.mp3, video.mp4,
       Example_Output.txt (actual test runs).
The three sample files are copied from the original Assignments.zip.

1. Extract this archive. Open two terminals in Assignment_8_TCP_File_Transfer.
2. Receiver terminal: gcc receiver.c -o receiver && ./receiver
3. Sender terminal:   gcc sender.c -o sender && ./sender
4. Choose 1 (text), 2 (audio), or 3 (video). Restart both programs for each test.
5. Verify the outputs from either terminal:
   cmp sample.txt received.txt && echo 'Text files are identical'
   cmp audio.mp3 received.mp3 && echo 'Audio files are identical'
   cmp video.mp4 received.mp4 && echo 'Video files are identical'
   Run the appropriate comparison after each transfer.

TCP port: 9301. Both programs use 127.0.0.1 (same machine).
If the port is occupied, stop your previous receiver or change PORT in both files.
Wireshark: capture on lo, display filter tcp.port == 9301.

Protocol: 41-byte header (type: 1 byte, filename: 32 zero-padded bytes,
size: 8 bytes in big-endian order), file bytes, 4-byte FNV-1a checksum
in network byte order, then sender shutdown(SHUT_WR). Receiver verifies
size, checksum, end of stream, and successful file closing/rename before
returning one byte (1 success, 0 failure). Sender waits for confirmation.
The checksum is a simple non-cryptographic integrity check, not security.
The application reads/writes blocks up to 1024 bytes; TCP segments and recv
calls need not align with these blocks. Progress prints the first three,
every 100th and final block to avoid flooding the terminal.

A failed transfer removes its newly created .part file and leaves any
previous verified output unchanged. A successful transfer replaces the
corresponding received file. If an earlier process was forcibly stopped
and left a .part file, check it and remove it manually before retrying.
The receiver handles one connection and then exits. It is a local lab
simulation, not FTP, not UDP, and not a production file server. No network
stall timeout is implemented. Essential socket, file and console I/O
functions are retained; string copying and checksum loops are manual.
