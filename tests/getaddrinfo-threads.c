// getaddrinfo() is thread-safe, also when the first lookups of a process start on several threads at once.
// Only the first lookups can race for one-time initialization, so every round is a new process.
//
// Programs built for a macOS before 15.4 share one _res between all threads, so build for an older one.
//
// Build: cc -Wall -mmacosx-version-min=11.0 -o getaddrinfo-threads getaddrinfo-threads.c
// Run:   ./getaddrinfo-threads [rounds]      (needs no network)

#include <netdb.h>
#include <pthread.h>
#include <spawn.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/wait.h>

#define THREADS 8

extern char** environ;
static atomic_int waiting = THREADS;
static atomic_int failed;

static void* lookup(void* arg)
{
	struct addrinfo hints = { .ai_family = AF_UNSPEC, .ai_socktype = SOCK_STREAM };
	struct addrinfo* list = NULL;

	atomic_fetch_sub(&waiting, 1);
	while (atomic_load(&waiting) > 0)
		;
	if (getaddrinfo("localhost", "443", &hints, &list) != 0 || list == NULL)
		atomic_fetch_add(&failed, 1);
	else
		freeaddrinfo(list);
	return NULL;
}

static int child(void)
{
	pthread_t threads[THREADS];

	for (int i = 0; i < THREADS; i++)
		pthread_create(&threads[i], NULL, lookup, NULL);
	for (int i = 0; i < THREADS; i++)
		pthread_join(threads[i], NULL);
	return atomic_load(&failed) != 0;
}

int main(int argc, char** argv)
{
	if (argc > 1 && strcmp(argv[1], "child") == 0)
		return child();

	int rounds = argc > 1 ? atoi(argv[1]) : 300;
	int crashed = 0, wrong = 0;
	struct rlimit none = { 0, 0 };
	char* args[] = { argv[0], "child", NULL };

	setrlimit(RLIMIT_CORE, &none);
	for (int i = 0; i < rounds; i++)
	{
		pid_t pid;
		int status;

		if (posix_spawn(&pid, argv[0], NULL, NULL, args, environ) != 0 || waitpid(pid, &status, 0) != pid)
		{
			perror("child");
			return 2;
		}
		if (WIFSIGNALED(status))
			crashed++;
		else if (WEXITSTATUS(status) != 0)
			wrong++;
	}

	printf("%s: %d processes, %d killed by a signal, %d with a failed lookup\n",
		crashed || wrong ? "FAIL" : "PASS", rounds, crashed, wrong);
	return crashed || wrong;
}
