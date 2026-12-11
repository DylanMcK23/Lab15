/*
 * Dylan McKinney
 * CPE2600-121
 * Lab 15 Final Project - Voting Machine
 * Functions that keep track of candidates, voters and vote counts
 * ballot.h
 */

#ifndef BALLOT_H
#define BALLOT_H

#include <stdio.h>
#include "vote.h"

// One person running in the election
typedef struct
{
    char name[MAX_NAME];
    int votes;
} candidate;

// One person who already voted
typedef struct
{
    char username[MAX_NAME];
    pid_t pid;
} voter;

// Everything about the election (both arrays use dynamic memory)
typedef struct
{
    candidate *candidates;
    int num_candidates;
    voter *voters;
    int num_voters;
} election;

// Reads the candidate names from a file (one name per line).
// Returns the number of candidates, or -1 if the file can't be opened.
int load_candidates(election *e, const char *filename);

// Tries to count a vote. Puts a message in reply.
// Returns 1 if the vote was counted, 0 if it was rejected.
int cast_vote(election *e, vote_msg *msg, char *reply);

// Prints the vote totals and the winner to a file (or stdout)
void print_results(election *e, FILE *out);

// Frees the dynamic memory
void free_election(election *e);

#endif