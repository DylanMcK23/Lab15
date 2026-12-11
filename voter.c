/*
 * Dylan McKinney
 * CPE2600-121
 * Lab 15 Final Project - Voting Machine
 * Voter terminal: sends one vote to the voting server and prints the reply
 * voter.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <time.h>
#include <unistd.h>
#include <mqueue.h>
#include <sys/stat.h>
#include "vote.h"

void print_usage(char *program)
{
    printf("Usage: %s -u username -c candidate_number\n", program);
    printf("  -u  your username (use quotes if it has spaces)\n");
    printf("  -c  number of the candidate you are voting for\n");
    printf("  -h  show this help\n");
}

int main(int argc, char *argv[])
{
    char *username = NULL;
    int candidate = 0;
    int opt;
    char reply_name[MAX_QUEUE_NAME];
    char reply[REPLY_SIZE];
    vote_msg msg;
    struct mq_attr attr;
    struct timespec timeout;
    mqd_t server_queue;
    mqd_t reply_queue;

    // command line options
    while ((opt = getopt(argc, argv, "u:c:h")) != -1)
    {
        switch (opt)
        {
            case 'u':
                username = optarg;
                break;
            case 'c':
                candidate = atoi(optarg);
                break;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }

    if (username == NULL || candidate < 1)
    {
        print_usage(argv[0]);
        return 1;
    }

    // fill in the vote
    memset(&msg, 0, sizeof(msg));
    msg.pid = getpid();
    strncpy(msg.username, username, MAX_NAME - 1);
    msg.candidate = candidate;

    // connect to the server's queue (it has to be running already)
    server_queue = mq_open(SERVER_QUEUE, O_WRONLY);
    if (server_queue == (mqd_t)-1)
    {
        printf("Could not reach the voting server. Is it running?\n");
        return 1;
    }

    // make my own queue so the server can send me a reply
    snprintf(reply_name, sizeof(reply_name), "%s%d", REPLY_PREFIX, (int)msg.pid);
    attr.mq_flags = 0;
    attr.mq_maxmsg = 1;
    attr.mq_msgsize = REPLY_SIZE;
    attr.mq_curmsgs = 0;
    reply_queue = mq_open(reply_name, O_CREAT | O_RDONLY, 0600, &attr);
    if (reply_queue == (mqd_t)-1)
    {
        perror("mq_open");
        mq_close(server_queue);
        return 1;
    }

    // send the vote
    if (mq_send(server_queue, (char *)&msg, sizeof(msg), 0) == -1)
    {
        perror("mq_send");
    }
    else
    {
        // wait up to 5 seconds for the server to answer
        clock_gettime(CLOCK_REALTIME, &timeout);
        timeout.tv_sec += 5;
        if (mq_timedreceive(reply_queue, reply, REPLY_SIZE, NULL, &timeout) == -1)
        {
            printf("No reply from the server.\n");
        }
        else
        {
            printf("%s\n", reply);
        }
    }

    // clean up
    mq_close(server_queue);
    mq_close(reply_queue);
    mq_unlink(reply_name);
    return 0;
}