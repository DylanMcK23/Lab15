# Lab 15 Final Project - Voting Machine

**Name:** Dylan McKinney
**Course/Section:** CPE2600-121

## Purpose
This program is a simple voting machine. One server program counts the votes
and a voter program sends the
votes to the server. The server makes sure that each username can only vote once and that
the candidate number is on the ballot. When the polls are closed it prints the
results and saves them to a .txt file.

## What is new in this project
The voters talk to the server with **POSIX message queues** (`mq_open`,
`mq_send`, `mq_receive`, `mq_timedreceive`). The program also uses `getopt`, `sigaction` (Ctrl+C closes the polls),
dynamic memory (`realloc` for the candidates and voters) and file input/output.

## Files
| File | What it does |
|------|--------------|
| `vote.h` | Vote message struct and queue names used by both programs |
| `ballot.h` / `ballot.c` | Loads candidates, counts votes, prints results |
| `server.c` | The voting server (`vote_server`) |
| `voter.c` | The voter terminal (`voter`) |
| `candidates.txt` | **Input file**: one candidate name per line (max 31 characters) |
| `Makefile` | Builds both programs |
| `vote_log.txt` | Made by the server: log of every vote that was accepted or rejected |
| `results.txt` | Made by the server: final results |

## Build
```
make
```
To remove the built files: `make clean`

## Usage
Start the server in one terminal:
```
./vote_server
```
Vote from other terminals:
```
./voter -u username -c candidate_number
```
Press **Ctrl+C** in the server terminal to close the polls.

## Sample run
Server terminal:
```
$ ./vote_server
Polls are open with 3 candidates. Press Ctrl+C to close the polls.
[PID 452] Accepted: alice voted for Alice Johnson
[PID 453] Accepted: bob voted for Bob Smith
[PID 454] Rejected: alice has already voted
[PID 455] Rejected: candidate 9 is not on the ballot
[PID 456] Accepted: dana voted for Alice Johnson
^C
Polls are closed.
===== ELECTION RESULTS =====
1. Alice Johnson                   2 votes
2. Bob Smith                       1 votes
3. Carla Gomez                     0 votes
Total votes: 3
The winner is:
  Alice Johnson
Results saved to results.txt
```
Voter terminals:
```
$ ./voter -u alice -c 1
Accepted: alice voted for Alice Johnson
$ ./voter -u alice -c 3
Rejected: alice has already voted
$ ./voter -u carl -c 9
Rejected: candidate 9 is not on the ballot
```
If the server is not running:
```
$ ./voter -u erin -c 2
Could not reach the voting server. Is it running?
```

## Notes
- Only one server can run at a time.