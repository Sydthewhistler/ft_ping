#include "ft_ping.h"

volatile sig_atomic_t	g_stop = 0;

static void	handle_sigint(int sig)
{
	(void)sig;
	g_stop = 1;
}

void	setup_signals(void)
{
	struct sigaction	sa;

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = handle_sigint;
	sigemptyset(&sa.sa_mask);
	sigaction(SIGINT, &sa, NULL);
}
