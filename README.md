<div align="center">

# 🍝 philosophers

**The dining philosophers problem, solved in C with threads and mutexes**

![C](https://img.shields.io/badge/C-4F86B0?style=flat-square&logo=c&logoColor=white)
![POSIX Threads](https://img.shields.io/badge/POSIX%20Threads-7BAFD4?style=flat-square)
![Mutex](https://img.shields.io/badge/Mutex-7BAFD4?style=flat-square)
![Concurrency](https://img.shields.io/badge/Concurrency-7BAFD4?style=flat-square)
![42 Madrid](https://img.shields.io/badge/42-Madrid-4F86B0?style=flat-square)

<img src="assets/table.svg" alt="Animation: five philosophers around a table take turns to eat, sleep and think, passing the forks between them" width="880" />

[🍽️ The problem](#️-the-problem) · [🚀 Getting started](#-getting-started) · [📈 Watch it run](#-watch-it-run) · [🧠 How it works](#-how-it-works) · [📚 What I learned](#-what-i-learned)

</div>

---

## 🍽️ The problem

A group of philosophers sit around a round table with a bowl of spaghetti in the middle. There is **one fork between each pair of philosophers**, and a philosopher needs **both forks next to them** to eat.

Every philosopher repeats the same cycle, and has to **start eating again before `time_to_die` runs out**:

<div align="center">
<img src="assets/cycle.svg" alt="Animation: one philosopher takes two forks, eats, sleeps and thinks; a bar shows the time left before dying, and it refills on every meal" width="880" />
</div>

| Rule | |
|---|---|
| 🧵 | Each philosopher is a **thread**. |
| 🍴 | Each fork is a **mutex**: only one philosopher can hold it at a time. |
| 💀 | If a philosopher goes `time_to_die` ms without starting a meal, **they die** and the simulation stops. |
| 🤐 | Philosophers don't talk to each other. |

The challenge: **nobody should starve**, there must be **no deadlocks** (everyone holding one fork and waiting forever) and **no data races**.

---

## 🚀 Getting started

**Requirements:** `cc` and `make`. Works on Linux and macOS.

```bash
git clone https://github.com/manuelcuesta2005/philosophers.git
cd philosophers
make
./philo 5 800 200 200
```

### Arguments

```bash
./philo <number_of_philosophers> <time_to_die> <time_to_eat> <time_to_sleep> [meals_per_philosopher]
```

| Argument | Meaning | Allowed values |
|---|---|---|
| `number_of_philosophers` | philosophers, and forks, at the table | 1 – 199 |
| `time_to_die` | ms a philosopher can live without starting a meal | more than 60 |
| `time_to_eat` | ms it takes to eat (holding both forks) | more than 60 |
| `time_to_sleep` | ms spent sleeping | more than 60 |
| `meals_per_philosopher` | *optional*: stop when everyone has eaten this many times | positive number |

Any other input (letters, negative numbers, too few arguments) is rejected with an error message.

### Output

Each line is `timestamp_in_ms philosopher_id action`, in colour:

| Message | Colour |
|---|---|
| `has taken the left fork` / `has taken the right fork` | 🟣 magenta |
| `is eating` | 🟢 green |
| `is sleeping` | 🟡 yellow |
| `is thinking` | 🔵 blue |
| `died` | 🔴 red |

---

## 📈 Watch it run

This is the **real output** of the program, drawn as a timeline. Every block is one line of the log:

<div align="center">
<img src="assets/timeline.svg" alt="Timeline of ./philo 5 800 200 200 3: philosophers 1 and 3 eat, then 2 and 5, then 4, in a cycle, until everyone has eaten 3 times" width="880" />
</div>

The philosophers fall into a fair rotation: **1 and 3** eat, then **2 and 5**, then **4**, and the cycle starts again. Two neighbours never eat at the same time.

<details>
<summary><b>💀 And when the times are too short?</b> Click to see a philosopher die</summary>
<br/>

<div align="center">
<img src="assets/timeline-death.svg" alt="Timeline of ./philo 4 310 200 100: philosopher 3 dies at 310 ms" width="880" />
</div>

```text
$ ./philo 4 310 200 100
0 1 has taken the left fork
0 1 has taken the right fork
0 1 is eating
0 3 has taken the left fork
0 3 has taken the right fork
0 3 is eating
200 3 is sleeping
200 1 is sleeping
200 2 has taken the left fork
200 2 has taken the right fork
200 2 is eating
200 4 has taken the left fork
200 4 has taken the right fork
200 4 is eating
300 1 is thinking
300 3 is thinking
310 3 died
```

The monitor detects the death within milliseconds, prints it, and no other line is printed after it.
</details>

<details>
<summary><b>🧪 More cases to try</b></summary>
<br/>

| Command | What should happen |
|---|---|
| `./philo 1 800 200 200` | there is only one fork: the philosopher takes it, can't eat, and dies at 800 ms |
| `./philo 5 800 200 200` | nobody dies, the simulation runs until you press `Ctrl-C` |
| `./philo 5 800 200 200 7` | nobody dies, it stops when everyone has eaten 7 times |
| `./philo 4 310 200 100` | a philosopher dies at 310 ms |
</details>

---

## 🧠 How it works

```text
                        main thread
                             │  parse arguments, create forks (mutexes)
          ┌────────┬─────────┼─────────┬────────┐
          ▼        ▼         ▼         ▼        ▼
      philo 1  philo 2   philo 3   philo 4  philo 5     ← one thread each
          └────────┴─────────┼─────────┴────────┘
                             ▼
                      monitor thread                     ← checks deaths and meals
```

<details open>
<summary><b>🚦 No deadlock: a philosopher only takes forks when both are free</b></summary>
<br/>

Each philosopher has a state: `THINKING`, `HUNGRY` or `EATING`. Before taking any fork, a hungry philosopher checks that **neither neighbour is eating**. This idea comes from Dijkstra and Tanenbaum's classic solution:

```c
bool can_eat(size_t i, t_program *program)
{
    left  = (i + total_philos - 1) % total_philos;
    right = (i + 1) % total_philos;
    return (state[i] == HUNGRY
        && state[left]  != EATING
        && state[right] != EATING);
}
```

Philosophers with an even id also start 200 ms later, so the first round is already split into two groups.
</details>

<details>
<summary><b>👁️ The monitor thread</b></summary>
<br/>

An extra thread loops over every philosopher and checks:

- **Death:** `now - last_meal >= time_to_die` → prints `died` and sets the shared `dead` flag. Every philosopher checks that flag and stops.
- **Meals:** if a meal count was given and everyone has reached it, it stops the simulation.
</details>

<details>
<summary><b>🔒 No data races: what each mutex protects</b></summary>
<br/>

| Mutex | Protects |
|---|---|
| `forks[i]` | each fork, so only one philosopher can hold it |
| `last_eaten_time_lock` | the time of each philosopher's last meal (written by the philosopher, read by the monitor) |
| `monitor_lock` | the state array (`THINKING` / `HUNGRY` / `EATING`) |
| `dead_lock` | the shared "someone died" flag |
| `meal_lock` | the counter of philosophers that have finished their meals |
| `write_lock` | `printf`, so lines are never mixed and nothing is printed after a death |
</details>

<details>
<summary><b>⏱️ Precise timing</b></summary>
<br/>

`usleep()` can oversleep, so `ft_usleep()` sleeps in short 0.5 ms steps and checks the real time with `gettimeofday()` until the target is reached.
</details>

---

## 🗂️ Project structure

```text
philosophers/
├── philo.h               # data structures, states and colours
├── philo.c               # main: parse, start threads and monitor, join, clean up
└── src/
    ├── parse.c           # argument validation
    ├── init.c            # program, forks and philosophers set-up
    ├── philo_routine.c   # the eat → sleep → think loop
    ├── monitor_philo.c   # taking/putting forks and the monitor thread
    └── utils.c           # time, precise sleep, printing and cleanup
```

---

## 📚 What I learned

- 🧵 **Threads:** creating and joining them with `pthread_create` and `pthread_join`.
- 🔒 **Mutexes:** protecting every piece of shared data, and doing it without slowing everything down.
- 🚦 **Deadlocks and starvation:** why the naive solution blocks, and how to design one that doesn't.
- 🐛 **Data races:** spotting which data is shared between threads and protecting all of it.
- ⏱️ **Time:** measuring and sleeping with millisecond precision.

---

## 👤 Author

<div align="center">

<a href="https://github.com/manuelcuesta2005"><img src="assets/author-manuelcuesta2005.svg" alt="Manuel Cuesta (@manuelcuesta2005)" width="400" /></a>

Made at **42 Madrid**.

</div>
