# Hardware Communication

This outlines the protocol specification for the communication between the Brain and the Board. The protocol is diff-based. We only send the info that changed, there is no need to send all the board every time.

## Transport & Message Set

### Transport & Framing

To be more reliable, we should use the USB Serial (UART over USB CDC) with 115200 baud rate, instead of using a Wi-Fi connection. The message is newline-terminated so it is easy to parse and easy to debug/test.

### Message Set

The messages are divided in 3 kinds. The messages [sent by the Brain](#brain-to-board), [sent by the Board](#board-to-brain) and [error codes](#error-codes).

### Brain to Board

| Message | Meaning |
| --- | --- |
| DIFF \<seq> \<Stone:row,col>... | Accepts one or more cell (Stone:row,col) data. Stone can be B(lack), W(hite), E(mpty) |
| PASS_ACK \<seq> \<who> | Confirms a pass by \<who>. Increments `seq` |
| SYNC \<seq> \<turn> \<board> | Triggered by HELLO, RESET or `seq` mismatch. Sends the correct `seq`, the Stone and the full board ((0,0) to (8,8)) |
| ERR \<reason> \[\<row> \<col>] | Rejects an invalid input without incrementing `seq` |
| GAME_OVER \<winner> \<score> | Sends which Stone (B or W) won and show the score |

### Board to Brain

| Message | Meaning |
| --- | --- |
| HELLO | Sent once on the MCU boot. Triggers a SYNC from the Brain |
| PRESS \<row> \<col> | Intersection button pressed. (0-based indexes) |
| PASS | Pass button pressed |
| RESET | New Game button pressed |
| SYNC_REQ | ask the Brain for a full snapshot if `seq` mismatches |

### Error Codes

| Message | Meaning |
| --- | --- |
| OCCUPIED | Intersection has a stone |
| SUICIDE | Illegal suicide move |
| KO | Violates simple Ko rule |
| GAME_OVER | Move sent after game ended (needs a RESET) |
| UNKNOWN | Unrecognized message |

## Avoiding state drift

In diff-based protocols it is common to happen state drift. To avoid this, we add [sequence number](#seq) (`seq`) and a [fallback](#sync) (`SYNC`).

### seq

`seq` is a wrapping `uint8_t` (`0..255`) owned by the **Brain**:

- Starts at `0` on startup and resets to `0` on `RESET`.
- Increments by `1` modulo `256` (`(seq + 1) % 256`) on every accepted state change (`DIFF` or `PASS_ACK`).
- Does **not** increment on `ERR`.
- The **Board** stores `last_seq` and expects each incoming `DIFF` / `PASS_ACK` to have `seq == (last_seq + 1) % 256`. If it receives any other value, it ignores the diff and sends `SYNC_REQ`.

```mermaid
sequenceDiagram
    participant Board
    participant Brain

    Note over Board,Brain: Both start at seq = 0

    Board->>Brain: PRESS 3 4
    Brain-->>Board: DIFF 1 B:3,4
    Note right of Brain: AI computes move...
    Brain-->>Board: DIFF 2 W:4,4

    Board->>Brain: PRESS 2 2
    
    Note over Board,Brain: Suppose DIFF 3 is dropped on the wire
    Brain--xBoard: DIFF 3 B:2,2 (lost!)
    Brain-->>Board: DIFF 4 W:2,3

    Note left of Board: Expected seq 3, got 4!
    Board->>Brain: SYNC_REQ
    Brain-->>Board: SYNC 4 B <81-char-board>
    Note left of Board: All LEDs restored, last_seq = 4
```

### SYNC

`SYNC <seq> <turn> <board>` is the full-state recovery message. `<board>` is an 81-character row-major string (`(0,0)` to `(8,8)`) using the same cell characters as `DIFF`: `B` (Black), `W` (White), and `E` (Empty).

**Triggered by:**
1. **`HELLO`** — Board booted or reconnected.
2. **`RESET`** — User requested a new game (`seq` resets to `0`, all 81 cells become `E`).
3. **`SYNC_REQ`** — Board detected a `seq` mismatch.

**When the Board receives `SYNC`:**
1. Overwrites all 81 LEDs to match `<board>`.
2. Sets `last_seq = <seq>`.
3. Updates input state based on `<turn>` (accepting presses on the human's turn).

## Edge Cases

- **Button presses while AI is thinking:** After sending `PRESS` or `PASS`, the Board should ignore further board presses until it receives either `ERR` (let human retry) or the AI's reply (`DIFF`, `PASS_ACK`, or `GAME_OVER`). As a safeguard, the Brain also ignores/flushes any incoming `PRESS` or `PASS` lines while MCTS is running.
- **Illegal moves (`ERR`):** The Brain does not modify `GameState` and does **not** increment `seq`. If `<row> <col>` is provided, the Board briefly blinks that LED to signal the invalid move and stays on the human's turn.
- **MCU reboot or USB reconnect mid-game:** On boot, the Board sends `HELLO`. The Brain replies with `SYNC` containing the ongoing game's state, restoring all LEDs without losing progress.
- **Button debouncing:** The Board must debounce physical button presses locally (~30–50 ms) before sending `PRESS`, `PASS`, or `RESET` so a single press never fires twice.
- **Multiple captures in one move:** A single `DIFF` lists both the newly placed stone and all captured stones turned back to `E` (e.g., `DIFF 7 B:3,4 E:3,5 E:4,5`), keeping the entire move atomic under one `seq`.
