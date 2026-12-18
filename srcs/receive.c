#include "ft_ping.h"

static double	elapsed_ms(const uint8_t *payload)
{
	struct timeval	sent;
	struct timeval	now;

	memcpy(&sent, payload, sizeof(sent));
	gettimeofday(&now, NULL);
	return ((now.tv_sec - sent.tv_sec) * 1000.0
		+ (now.tv_usec - sent.tv_usec) / 1000.0);
}

static void	update_rtt(t_ping *ping, double rtt)
{
	if (ping->received == 0 || rtt < ping->rtt_min)
		ping->rtt_min = rtt;
	if (ping->received == 0 || rtt > ping->rtt_max)
		ping->rtt_max = rtt;
	ping->rtt_sum += rtt;
	ping->rtt_sum_sq += rtt * rtt;
	ping->received++;
}

static const char	*error_str(struct icmphdr *icmp)
{
	if (icmp->type == ICMP_TIME_EXCEEDED)
		return ("Time to live exceeded");
	if (icmp->code == ICMP_NET_UNREACH)
		return ("Destination Net Unreachable");
	if (icmp->code == ICMP_HOST_UNREACH)
		return ("Destination Host Unreachable");
	if (icmp->code == ICMP_PORT_UNREACH)
		return ("Destination Port Unreachable");
	return ("Destination Unreachable");
}

// erreur ICMP : le payload contient l'en-tete IP + 8 octets de notre requete
static int	handle_error(t_ping *ping, struct icmphdr *icmp, ssize_t len,
		const char *from)
{
	struct iphdr	*inner_ip;
	struct icmphdr	*inner_icmp;

	if (len < (ssize_t)(2 * sizeof(*icmp) + sizeof(*inner_ip)))
		return (0);
	inner_ip = (struct iphdr *)(icmp + 1);
	if (len < (ssize_t)(2 * sizeof(*icmp) + inner_ip->ihl * 4))
		return (0);
	inner_icmp = (struct icmphdr *)((uint8_t *)inner_ip + inner_ip->ihl * 4);
	if (inner_icmp->type != ICMP_ECHO
		|| ntohs(inner_icmp->un.echo.id) != ping->pid)
		return (0);
	if (!ping->opts.quiet)
		printf("%zd bytes from %s: %s\n", len, from, error_str(icmp));
	return (1);
}

static int	handle_echo(t_ping *ping, struct icmphdr *icmp, ssize_t len,
		struct iphdr *ip)
{
	char	from[INET_ADDRSTRLEN];
	double	rtt;

	if (len < (ssize_t)(sizeof(*icmp) + sizeof(struct timeval))
		|| ntohs(icmp->un.echo.id) != ping->pid)
		return (0);
	rtt = elapsed_ms((uint8_t *)(icmp + 1));
	update_rtt(ping, rtt);
	inet_ntop(AF_INET, &ip->saddr, from, sizeof(from));
	if (!ping->opts.quiet)
		printf("%zd bytes from %s: icmp_seq=%u ttl=%d time=%.3f ms\n",
			len, from, ntohs(icmp->un.echo.sequence), ip->ttl, rtt);
	return (1);
}

static int	handle_packet(t_ping *ping, uint8_t *buf, ssize_t len)
{
	struct iphdr	*ip;
	struct icmphdr	*icmp;
	char			from[INET_ADDRSTRLEN];

	ip = (struct iphdr *)buf;
	if (len < (ssize_t)sizeof(*ip) || len < ip->ihl * 4 + (ssize_t)sizeof(*icmp))
		return (0);
	icmp = (struct icmphdr *)(buf + ip->ihl * 4);
	len -= ip->ihl * 4;
	if (icmp->type == ICMP_ECHOREPLY)
		return (handle_echo(ping, icmp, len, ip));
	inet_ntop(AF_INET, &ip->saddr, from, sizeof(from));
	if (icmp->type == ICMP_TIME_EXCEEDED || icmp->type == ICMP_DEST_UNREACH)
		return (handle_error(ping, icmp, len, from));
	if (ping->opts.verbose && icmp->type != ICMP_ECHO)
		printf("%zd bytes from %s: type = %d, code = %d\n",
			len, from, icmp->type, icmp->code);
	return (0);
}

// 1 = reponse traitee, 0 = timeout, -1 = interrompu ou erreur
int	recv_reply(t_ping *ping)
{
	uint8_t	buf[RECV_BUF_SIZE];
	ssize_t	len;

	while (!g_stop)
	{
		len = recvfrom(ping->sockfd, buf, sizeof(buf), 0, NULL, NULL);
		if (len < 0)
		{
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				return (0);
			if (errno != EINTR)
				perror("ft_ping: recvfrom");
			return (-1);
		}
		if (handle_packet(ping, buf, len))
			return (1);
	}
	return (-1);
}
