#include "ft_ping.h"

void	resolve_target(t_ping *ping)
{
	struct addrinfo	hints; // format attendu
	struct addrinfo	*res; //resultats
	int				ret;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET; //que ipv4
	hints.ai_socktype = SOCK_RAW; //raw, on fait le pakcet nous
	hints.ai_protocol = IPPROTO_ICMP; //ICMP
	ret = getaddrinfo(ping->target_raw, NULL, &hints, &res); //r2solution DNS ou conversion ip
	if (ret != 0)
	{
		fprintf(stderr, "ft_ping: unknown host\n");
		exit(EXIT_FAILURE);
	}
	memcpy(&ping->dest, res->ai_addr, sizeof(ping->dest));
	freeaddrinfo(res);
	if (!inet_ntop(AF_INET, &ping->dest.sin_addr,
			ping->target_ip, sizeof(ping->target_ip))) //adresse binaire -> chaine lisible
	{
		perror("ft_ping: inet_ntop");
		exit(EXIT_FAILURE);
	}
}
