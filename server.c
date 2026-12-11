/*
 * Dylan McKinney
 * CPE2600-121
 * Lab 15 Final Project - Voting Machine
 * Voting server: gets votes from voter terminals using a POSIX message queue
 * server.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include <mqueue.h>
#include <sys/stat.h>
#include "vote.h"
#include "ballot.h"

// set to 0 when Ctrl+C is pressed to close the polls
static volatile sig_atomic_t polls_open = 1;

void handle_sigint(int sig)
{
    (void)sig;
    polls_open = 0;
}

// Sends a text reply to the voter's own queue (name is prefix + PID)
void send_reply(pid_t pid, const char *text)
{
    char queue_name[MAX_QUEUE_NAME];
    mqd_t reply_queue;

    snprintf(queue_name, sizeof(queue_name), "%s%d", REPLY_PREFIX, (int)pid);
    reply_queue = mq_open(queue_name, O_WRONLY);
    if (reply_queue == (mqd_t)-1)
    {
        return;     // voter is already gone, nothing to do
    }
    mq_send(reply_queue, text, strlen(text) + 1, 0);
    mq_close(reply_queue);
}

void print_usage(char *program)
{
    printf("Usage: %s [-f candidate_file] [-o results_file]\n", program);
    printf("  -f  file with one candidate name per line (default candidates.txt)\n");
    printf("  -o  file to save the results in (default results.txt)\n");
    printf("  -h  show this help\n");
}

int main(int argc, char *argv[])
{
    char *candidate_file = "candidates.txt";
    char *results_file = "results.txt";
    char reply[REPLY_SIZE];
    int opt;
    int accepted;
    ssize_t bytes;
    election e;
    vote_msg msg;
    struct mq_attr attr;
    struct sigaction sa;
    mqd_t queue;
    FILE *log;
    FILE *results;

    // command line options
    while ((opt = getopt(argc, argv, "f:o:h")) != -1)
    {
        switch (opt)
        {
            case 'f':
                candidate_file = optarg;
                break;
            case 'o':
                results_file = optarg;
                break;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }

    // load the candidates
    if (load_candidates(&e, candidate_file) <= 0)
    {
        printf("Could not load any candidates from %s\n", candidate_file);
        free_election(&e);
        return 1;
    }

    log = fopen("vote_log.txt", "w");
    if (log == NULL)
    {
        printf("Could not open vote_log.txt\n");
        free_election(&e);
        return 1;
    }

    // Ctrl+C closes the polls (no SA_RESTART so mq_receive gets interrupted)
    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);

    // make the message queue (delete an old one first if it was left behind)
    mq_unlink(SERVER_QUEUE);
    attr.mq_flags = 0;
    attr.mq_maxmsg = 10;
    attr.mq_msgsize = sizeof(vote_msg);
    attr.mq_curmsgs = 0;
    queue = mq_open(SERVER_QUEUE, O_CREAT | O_RDONLY, 0600, &attr);
    if (queue == (mqd_t)-1)
    {
        perror("mq_open");
        fclose(log);
        free_election(&e);
        return 1;
    }

    printf("Polls are open with %d candidates. Press Ctrl+C to close the polls.\n",
           e.num_candidates);

    // main loop: wait for a vote, count it, tell the voter
    while (polls_open)
    {
        bytes = mq_receive(queue, (char *)&msg, sizeof(msg), NULL);
        if (bytes == -1)
        {
            if (errno == EINTR)
            {
                continue;   // Ctrl+C, the while condition will stop the loop
            }
            perror("mq_receive");
            break;
        }

        msg.username[MAX_NAME - 1] = '\0';  // make sure the name ends

        accepted = cast_vote(&e, &msg, reply);

        printf("[PID %d] %s\n", (int)msg.pid, reply);
        fprintf(log, "PID %d, user %s, candidate %d, %s\n", (int)msg.pid, msg.username,
                msg.candidate, accepted ? "ACCEPTED" : "REJECTED");
        fflush(log);

        send_reply(msg.pid, reply);
    }

    // polls are closed, show and save the results
    printf("\nPolls are closed.\n");
    print_results(&e, stdout);

    results = fopen(results_file, "w");
    if (results != NULL)
    {
        print_results(&e, results);
        fclose(results);
        printf("Results saved to %s\n", results_file);
    }

    // clean up
    mq_close(queue);
    mq_unlink(SERVER_QUEUE);
    fclose(log);
    free_election(&e);
    return 0;
}