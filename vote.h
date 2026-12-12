/*
 * Dylan McKinney
 * CPE2600-121
 * Lab 15 Final Project - Voting Machine
 * Message format and names shared by the server and the voter
 * vote.h
 */

#ifndef VOTE_H
#define VOTE_H

#include <sys/types.h>

#define SERVER_QUEUE "/vote_server_queue"   // queue the voters send votes to
#define REPLY_PREFIX "/vote_reply_"         // voter's own reply queue is this + PID
#define MAX_QUEUE_NAME 64
#define MAX_NAME 32                         // longest username/candidate name (31 chars)
#define REPLY_SIZE 128                      // longest reply text from the server

// One vote sent from a voter terminal to the server
typedef struct
{
    pid_t pid;                  // PID of the voter program
    char username[MAX_NAME];    // who is voting
    int candidate;              // candidate number (1, 2, 3, ...)
} vote_msg;

#endif