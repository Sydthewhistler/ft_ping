#include "ft_ping.h"

void	print_stats(t_ping *ping)
{
	double	avg;
	double	stddev;
	int		loss;

	loss = 0;
	if (ping->sent > 0)
		loss = (int)((ping->sent - ping->received) * 100 / ping->sent);
	printf("\n--- %s ping statistics ---\n", ping->target_raw);
	printf("%ld packets transmitted, %ld packets received, %d%% packet loss\n",
		ping->sent, ping->received, loss);
	if (ping->received == 0)
		return ;
	avg = ping->rtt_sum / ping->received;
	stddev = ping->rtt_sum_sq / ping->received - avg * avg;
	stddev = stddev > 0 ? sqrt(stddev) : 0;
	printf("round-trip min/avg/max/stddev = %.3f/%.3f/%.3f/%.3f ms\n",
		ping->rtt_min, avg, ping->rtt_max, stddev);
}
