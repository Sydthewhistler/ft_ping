#include "ft_ping.h"

static void	init_ping(t_ping *ping)
{
	ping->pid = getpid() & 0xFFFF;
	ping->seq = 0;
	ping->sent = 0;
	ping->received = 0;
	ping->rtt_min = 0;
	ping->rtt_max = 0;
	ping->rtt_sum = 0;
	ping->rtt_sum_sq = 0;
}

static void	ping_loop(t_ping *ping)
{
	long	iter;

	iter = 0;
	while (!g_stop)
	{
		send_ping(ping);
		iter++;
		recv_reply(ping);
		if (ping->opts.count > 0 && iter >= ping->opts.count)
			break ;
		if (!g_stop)
			sleep(ping->opts.interval);
	}
}

int	main(int argc, char **argv)
{
	t_ping	ping;

	parse_args(argc, argv, &ping);
	if (ping.opts.help)
	{
		usage(argv[0]);
		return (EXIT_SUCCESS);
	}
	resolve_target(&ping);
	create_socket(&ping);
	init_ping(&ping);
	setup_signals();
	printf("PING %s (%s): %d data bytes", ping.target_raw, ping.target_ip,
		DEFAULT_PKT_SIZE);
	if (ping.opts.verbose)
		printf(", id 0x%04x = %u", ping.pid, ping.pid);
	printf("\n");
	ping_loop(&ping);
	print_stats(&ping);
	close(ping.sockfd);
	if (ping.received == 0)
		return (EXIT_FAILURE);
	return (EXIT_SUCCESS);
}
