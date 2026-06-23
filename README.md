# 🎲 LPC2129 Dice Game – Embedded C Project

A **2-player dice game** built on the **LPC2129 ARM7 microcontroller**.  
Players press their buttons to roll a virtual dice. The game runs for **5 rounds**, and the player with the **highest total score wins**.  
Scores are shown on **7-segment displays** and a **16x2 LCD**.

\---

## 

## 🧰 Hardware Used

|Component|Details|
|-|-|
|Microcontroller|LPC2129 (ARM7TDMI-S, 60 MHz)|
|LCD|LM016L — 16×2 Character LCD|
|7-Segment Display (P1)|2-digit common anode — connected to PORT0|
|7-Segment Display (P2)|2-digit common anode — connected to PORT1|
|Push Button SW1|Player 1 Roll — EINT1 (P0.14)|
|Push Button SW2|Player 2 Roll — EINT2 (P0.15)|
|Push Button SW3|Start / Restart — connected to PORT0|

\---

## 📁 File Structure

```
dice\_game/
│
├── dice.c        ← Main game logic (players, rounds, ISR, display)
├── lcd.h         ← LCD driver (init, send command, send data, print string)
├── timer.h       ← Timer delay functions (delay\_ms, delay\_sec using Timer0)
└── README.md     ← This file
```

\---

## ⚙️ How the Code Works — Simple Explanation

### 🔷 1. `timer.h` — Delay Functions

The LPC2129 has hardware timers. We use **Timer 0 (T0)** for delays.

```c
void delay\_ms(unsigned char ms)
{
    T0PR = 15000 - 1;   // Prescaler: divides 15MHz clock → 1ms per tick
    T0TCR = 0x01;       // Start timer
    while(T0TC < ms);   // Wait until timer count reaches 'ms'
    T0TCR = 0x03;       // Stop + Reset timer
    T0TCR = 0x00;
}
```

**Simple idea:**

* Crystal = 12 MHz → PLL → CPU clock = 60 MHz → PCLK = 15 MHz
* `T0PR = 15000 - 1` means every 15000 clock ticks = 1 millisecond
* So `delay\_ms(10)` waits 10 milliseconds

\---

### 🔷 2. `lcd.h` — LCD Driver

The LCD is connected in **4-bit mode** (uses only 4 data pins to save GPIO).

```
LCD Pin → LPC2129 Port0
RS      → P0.2
EN      → P0.3
D4–D7   → P0.4–P0.7
```

**Key functions:**

|Function|What it does|
|-|-|
|`init()`|Sets GPIO direction, sends init commands to LCD|
|`lcd\_cmd(cmd)`|Sends a command (e.g., clear screen = 0x01)|
|`data(ch)`|Sends one character to display|
|`lcd\_str(str)`|Sends full string (calls `data()` for each character)|
|`enable()`|Pulses the EN pin to latch data into LCD|

**4-bit sending (MSB first, then LSB):**

```c
// Send command 0x80 (go to line 1, position 0):
// Step 1: Send upper nibble 0x8 → pins D7-D4
// Step 2: Send lower nibble 0x0 → pins D7-D4
```

**Custom dice face characters:**

```c
unsigned char customChar\[6]\[8] = {
    {0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00}, // face 1 (one dot)
    {0x00, 0x00, 0x00, 0x08, 0x00, 0x02, 0x00, 0x00}, // face 2 (two dots)
    ...
};
```

Each custom character is 8 bytes = 8 rows of 5 pixels. These are stored in LCD's CGRAM (Character Generator RAM) using `lcd\_cmd(0x40)`.

\---

### 🔷 3. Interrupts (ISR) — Button Press Detection

The LPC2129 has **External Interrupts (EINT)**. When a player presses their button, the CPU immediately stops what it's doing and runs the ISR.

```c
void sw1(void) \_\_irq     // Player 1 button (EINT1)
{
    EXTINT = 1 << 1;     // Clear the interrupt flag
    if(player != 2)      // Only allow if it's Player 1's turn
        flag = 2;        // Set flag to indicate Player 1 rolled
    VICVectAddr = 0;     // Tell VIC (interrupt controller) we're done
}
```

**`flag` variable controls game flow:**

|flag value|Meaning|
|-|-|
|1|Waiting for a player to press their button|
|2|Player 1 pressed their button → call `player1()`|
|3|Player 2 pressed their button → call `player2()`|
|0|Both players rolled → check round result|

> \*\*Why `volatile`?\*\*  
> Variables changed inside an ISR must be declared `volatile`. This tells the compiler:  
> \*"Don't cache this variable — always read it fresh from memory."\*

\---

### 🔷 4. `player1()` and `player2()` — Rolling the Dice

```c
void player1()
{
    p1\_count = 1;                        // Mark that Player 1 has rolled this round
    dice1 = (rand() % 6) + 1;           // Random number: 1 to 6
    p1 += dice1;                         // Add to Player 1's total score

    lcd\_str("Player 1 : ");
    data(dice1 - 1);                     // Show custom dice face on LCD
    data(dice1 + 48);                    // Show number ('1'=49, '2'=50... in ASCII)

    // Countdown timer: show 6,5,4,3,2,1 before switching turns
    T1PR = 15000000 - 1;                 // Timer1 Prescaler → 1 second per tick
    T1TCR = 0x01;                        // Start Timer1
    while(T1TC < 6)                      // Wait 6 seconds with live countdown
    {
        lcd\_cmd(0x8f);
        data((unsigned char)T1TC + 48);  // Show countdown digit on LCD
    }

    flag = 0;    // Signal: Player 1 done
    player = 2;  // Now it's Player 2's turn
}
```

**`rand() % 6 + 1` explained:**

* `rand()` gives a big random number
* `% 6` gives remainder 0–5
* `+ 1` shifts it to 1–6

**Why `srand(T1TC)`?**

* Timer counter value at startup is semi-random
* Using it as a **seed** makes `rand()` give different results every game

\---

### 🔷 5. `segment1()` and `segment2()` — 7-Segment Display

A 7-segment display has 7 LED segments (a–g). We send a byte where each bit controls one segment.

```c
unsigned char seg\[] = {
    0xC0, // 0
    0xF9, // 1
    0xA4, // 2
    0xB0, // 3
    0x99, // 4
    0x92, // 5
    0x82, // 6
    0xF8, // 7
    0x80, // 8
    0x90  // 9
};
```

**Common Anode display → logic is inverted:**

* `0` bit = segment ON
* `1` bit = segment OFF

**Multiplexing (for 2-digit display):**

```c
// Show TENS digit
IOSET0 |= (seg\[p1/10]) << 16;
IOSET0 |= 1 << 23;    // Enable digit 1 (tens place)
delay\_ms(5);

// Show UNITS digit
IOSET0 |= (seg\[p1%10]) << 16;
IOSET0 |= 1 << 24;    // Enable digit 2 (units place)
delay\_ms(5);
```

**Why two separate `delay\_ms(5)`?**  
Only one digit is ON at a time. By switching fast (every 5ms), human eye sees both digits at once. This is called **time-division multiplexing**.

\---

### 🔷 6. Game Logic Flow

```
Power ON
   │
   ▼
show "ROUND 1... Player 1 Start"
   │
   ▼
Wait for Player 1 to press SW1 ──→ sw1() ISR sets flag=2
   │
   ▼
player1() → roll dice → add score → countdown 6 sec → flag=0, player=2
   │
   ▼
Wait for Player 2 to press SW2 ──→ sw2() ISR sets flag=3
   │
   ▼
player2() → roll dice → add score → countdown 6 sec → flag=0, player=1
   │
   ▼
Both rolled? (p1\_count==1 \&\& p2\_count==1)
   │ YES
   ▼
match++ → reset counts → next round
   │
   ▼
match == 6? (5 rounds complete)
   │ YES
   ▼
Compare p1 vs p2 → Show winner on LCD
```

\---

## 🔌 GPIO Pin Mapping

### PORT 0 — Player 1 Display + LCD

|Pin|Connected To|
|-|-|
|P0.2|LCD RS|
|P0.3|LCD EN|
|P0.4–P0.7|LCD D4–D7|
|P0.14|SW1 (Player 1 button, EINT1)|
|P0.15|SW2 (Player 2 button, EINT2)|
|P0.16–P0.22|Player 1 segment data (a–g)|
|P0.23|Player 1 digit 1 enable (tens)|
|P0.24|Player 1 digit 2 enable (units)|

### PORT 1 — Player 2 Display

|Pin|Connected To|
|-|-|
|P1.16–P1.22|Player 2 segment data (a–g)|
|P1.23|Player 2 digit 1 enable (tens)|
|P1.24|Player 2 digit 2 enable (units)|

\---

## 🛠️ Build \& Flash (Keil µVision)

1. Open **Keil µVision**
2. Create a new project → select **LPC2129**
3. Add files: `dice.c`, `lcd.h`, `timer.h`
4. Add `lpc21xx.h` header (comes with Keil LPC2100 pack)
5. Set CPU clock to **60 MHz** (12 MHz crystal × PLL × 5)
6. Build → Flash using **Flash Magic** or **JTAG**

\---

## 📐 Key Concepts Used

|Concept|Where Used|
|-|-|
|GPIO Output|LCD, 7-segment display|
|GPIO Input|Push buttons|
|External Interrupts (EINT1, EINT2)|Player button press detection|
|VIC (Vectored Interrupt Controller)|Setting up ISR priority and address|
|Timer 0|Delay functions (delay\_ms, delay\_sec)|
|Timer 1|Seeding rand(), 6-second countdown|
|4-bit LCD communication|`lcd.h`|
|7-segment multiplexing|`segment1()`, `segment2()`|
|CGRAM custom characters|Dice faces on LCD|
|`volatile` keyword|Shared variables between ISR and main|
|`rand()` / `srand()`|Random dice roll|

\---

## 👤 Author

Embedded Systems Project — LPC2129 ARM7 Microcontroller  
Language: **Embedded C** | Tool: **Keil µVision** | Simulation: **Proteus**

