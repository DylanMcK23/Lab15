/*
 * Dylan McKinney
 * CPE2600-121
 * Lab 15 Final Project - Voting Machine
 * Keeps track of candidates, voters and vote counts
 * ballot.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ballot.h"

int load_candidates(election *e, const char *filename)
{
    char line[MAX_NAME];
    candidate *temp;
    FILE *fp;

    // start with an empty election
    e->candidates = NULL;
    e->num_candidates = 0;
    e->voters = NULL;
    e->num_voters = 0;

    fp = fopen(filename, "r");
    if (fp == NULL)
    {
        return -1;
    }

    while (fgets(line, MAX_NAME, fp) != NULL)
    {
        // remove the newline (and the \r if the file came from Windows)
        line[strcspn(line, "\r\n")] = '\0';

        // skip blank lines
        if (strlen(line) == 0)
        {
            continue;
        }

        // make the candidate array one bigger
        temp = realloc(e->candidates, (e->num_candidates + 1) * sizeof(candidate));
        if (temp == NULL)
        {
            fclose(fp);
            return -1;
        }
        e->candidates = temp;

        strcpy(e->candidates[e->num_candidates].name, line);
        e->candidates[e->num_candidates].votes = 0;
        e->num_candidates++;
    }

    fclose(fp);
    return e->num_candidates;
}

int cast_vote(election *e, vote_msg *msg, char *reply)
{
    int i;
    voter *temp;

    // username can't be empty
    if (strlen(msg->username) == 0)
    {
        snprintf(reply, REPLY_SIZE, "Rejected: no username given");
        return 0;
    }

    // candidate number has to be on the ballot
    if (msg->candidate < 1 || msg->candidate > e->num_candidates)
    {
        snprintf(reply, REPLY_SIZE, "Rejected: candidate %d is not on the ballot", msg->candidate);
        return 0;
    }

    // each username only gets one vote
    for (i = 0; i < e->num_voters; i++)
    {
        if (strcmp(e->voters[i].username, msg->username) == 0)
        {
            snprintf(reply, REPLY_SIZE, "Rejected: %s has already voted", msg->username);
            return 0;
        }
    }

    // remember this voter (make the voter array one bigger)
    temp = realloc(e->voters, (e->num_voters + 1) * sizeof(voter));
    if (temp == NULL)
    {
        snprintf(reply, REPLY_SIZE, "Rejected: server is out of memory");
        return 0;
    }
    e->voters = temp;
    strcpy(e->voters[e->num_voters].username, msg->username);
    e->voters[e->num_voters].pid = msg->pid;
    e->num_voters++;

    // count the vote (candidate numbers start at 1, array starts at 0)
    e->candidates[msg->candidate - 1].votes++;

    snprintf(reply, REPLY_SIZE, "Accepted: %s voted for %s",
             msg->username, e->candidates[msg->candidate - 1].name);
    return 1;
}

void print_results(election *e, FILE *out)
{
    int i;
    int most = 0;
    int num_tied = 0;

    fprintf(out, "===== ELECTION RESULTS =====\n");
    for (i = 0; i < e->num_candidates; i++)
    {
        fprintf(out, "%d. %-31s %d votes\n", i + 1, e->candidates[i].name, e->candidates[i].votes);

        if (e->candidates[i].votes > most)
        {
            most = e->candidates[i].votes;
        }
    }
    fprintf(out, "Total votes: %d\n", e->num_voters);

    if (most == 0)
    {
        fprintf(out, "No votes were cast.\n");
        return;
    }

    // count how many candidates have the most votes
    for (i = 0; i < e->num_candidates; i++)
    {
        if (e->candidates[i].votes == most)
        {
            num_tied++;
        }
    }

    if (num_tied > 1)
    {
        fprintf(out, "The election is a tie between:\n");
    }
    else
    {
        fprintf(out, "The winner is:\n");
    }
    for (i = 0; i < e->num_candidates; i++)
    {
        if (e->candidates[i].votes == most)
        {
            fprintf(out, "  %s\n", e->candidates[i].name);
        }
    }
}

void free_election(election *e)
{
    free(e->candidates);
    free(e->voters);
    e->candidates = NULL;
    e->voters = NULL;
    e->num_candidates = 0;
    e->num_voters = 0;
}