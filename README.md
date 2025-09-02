# 🎳 Bowling Score Parser — C Coursework

A C program that parses ten-pin bowling score strings and computes **frame-by-frame totals**, including correct handling of:
- Strikes
- Spares
- Gutter/Fault rolls
- Frame 10 bonuses
- Incomplete games
- Input validation

Built using **linked lists**, **queues**, **custom lexing/tokenization**, and conditional compilation for flexible scoreboard rendering.

---

## 🔧 How to Compile

### Task 1 (Basic Score List)
```bash
make task1
./task1 "547-9/5/8-X5/XX4/X"

make task2
./task2 "547-9/5/8-X5/XX4/X"

```
#### Memory leak check
make task1_test_memcheck
make task2_test_memcheck

## Features 

- Lexer + parser (custom token stream)

- Linked list frame representation

- Spare / strike score look-ahead

- Full validation with position reporting

- Conditional rendering (-DSCOREBOARD)

- GitLab CI + similarity score compliance


### Example output 

./task1 "547-9/5/8-X5/XX4/X"
547-9/5/8-X5/XX4/X: 9 16 31 49 57 77 97 121 141 161


./task2 "547-9/5/8-X5/XX4/X"
+-----------------------------------------+
|5 4|7 -|9 /|5 /|8 -|X  |5 /|X  |X  |4 / X|
|  9| 16| 31| 49| 57| 77| 97|121|141|  161|
+-----------------------------------------+





