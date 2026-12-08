Q06 — Selective Repeat

Selective Repeat with individual ACKs, per-frame timers and buffering. Sender window advances only past consecutive ACKed frames; window 3 blocks packet 5 until packet 2 is ACKed, window 5 allows all five first. Both peers send in turn; enter sample inputs at each terminal when prompted. Absolute frame IDs used for simulation. A selected frame is dropped once per direction. Logical times and short actual receive wait.

Timing convention: RTT (propagation only) = 2Tp; complete ACK cycle = Tt+2Tp (ACK transmission negligible). Displayed times are simulated, not measured laptop latency. Receiver has no retransmission timer; arrival/ACK time and elapsed time are shown.

See INPUTS_AND_COMMANDS.txt for compilation, execution and typed inputs.
