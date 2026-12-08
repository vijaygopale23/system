#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

struct Graph
{
    int vertex_count, edge_count, source, edges[100][3];
};

int main(void)
{
    struct Graph graph = { 0 };
    printf("Enter number of vertices: ");
    if (scanf("%d", &graph.vertex_count) != 1 || graph.vertex_count < 1 || graph.vertex_count > 10)
        return 1;
    printf("Enter number of edges: ");
    if (scanf("%d", &graph.edge_count) != 1 || graph.edge_count < 0 || graph.edge_count > 100)
        return 1;
    puts("Vertex Mapping:");
    for (int i = 0; i < graph.vertex_count; i++)
    {
        printf("%d = %c\n", i, 'A' + i);
    }
    puts("Enter edges (source destination weight):");
    for (int i = 0; i < graph.edge_count; i++)
    {
        int *edges = graph.edges[i];
        if (scanf("%d%d%d", edges, edges + 1, edges + 2) != 3 || edges[0] < 0 ||
            edges[0] >= graph.vertex_count || edges[1] < 0 || edges[1] >= graph.vertex_count ||
            edges[2] < 0 || edges[2] > 10000)
            return 1;
    }
    printf("Enter source vertex: ");
    if (scanf("%d", &graph.source) != 1 || graph.source < 0 || graph.source >= graph.vertex_count)
        return 1;
    printf("Source Node: %c\n", 'A' + graph.source);

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9316);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (sockfd < 0 ||
        sendto(sockfd, &graph, sizeof(graph), 0, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("sendto");
        return 1;
    }

    close(sockfd);
    puts("Graph sent successfully.");
    return 0;
}
