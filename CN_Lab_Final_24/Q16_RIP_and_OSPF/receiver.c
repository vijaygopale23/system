#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

struct Graph
{
    int vertex_count, edge_count, source, edges[100][3];
};

#define INF 1000000

void print_distances(int distance[], int vertex_count)
{
    printf("Node    ");
    for (int i = 0; i < vertex_count; i++)
    {
        printf("%5c", 'A' + i);
    }
    printf("\nDistance");
    for (int i = 0; i < vertex_count; i++)
    {
        if (distance[i] == INF)
        {
            printf("  INF");
        }
        else
        {
            printf("%5d", distance[i]);
        }
    }
    puts("");
}

void print_paths(int distance[], int previous[], int vertex_count, int source)
{
    puts("Destination  Cost  Next Hop  Shortest Path");
    for (int i = 0; i < vertex_count; i++)
    {
        printf("%c            ", 'A' + i);
        if (distance[i] == INF)
        {
            puts("INF   -");
            continue;
        }
        int path[10], path_length = 0, to = i;
        while (to >= 0 && path_length < vertex_count)
        {
            path[path_length++] = to;
            if (to == source)
                break;
            to = previous[to];
        }
        printf("%-6d%c         ", distance[i], path_length > 1 ? 'A' + path[path_length - 2] : '-');
        while (path_length)
        {
            path_length--;
            printf("%c%s", 'A' + path[path_length], path_length ? " -> " : "");
        }
        puts("");
    }
}

void dijkstra(struct Graph graph)
{
    int distance[10], previous[10], visited[10] = { 0 };
    for (int i = 0; i < graph.vertex_count; i++)
    {
        distance[i] = INF;
        previous[i] = -1;
    }
    distance[graph.source] = 0;
    puts("=== DIJKSTRA / OSPF ===\nInitial Distance Table:");
    print_distances(distance, graph.vertex_count);
    for (int step = 1; step <= graph.vertex_count; step++)
    {
        int from = -1;
        for (int i = 0; i < graph.vertex_count; i++)
        {
            if (!visited[i] && (from < 0 || distance[i] < distance[from]))
            {
                from = i;
            }
        }
        if (from < 0 || distance[from] == INF)
            break;
        visited[from] = 1;
        printf("\nSTEP %d: Selected %c, Minimum Distance %d\n", step, 'A' + from, distance[from]);
        for (int i = 0; i < graph.edge_count; i++)
        {
            if (graph.edges[i][0] == from)
            {
                int to = graph.edges[i][1], weight = graph.edges[i][2];
                printf("%c -> %c: %d + %d = %d", 'A' + from, 'A' + to, distance[from], weight,
                    distance[from] + weight);
                if (!visited[to] && distance[from] + weight < distance[to])
                {
                    distance[to] = distance[from] + weight;
                    previous[to] = from;
                    puts(" (Updated)");
                }
                else
                {
                    puts(" (No change)");
                }
            }
        }
        print_distances(distance, graph.vertex_count);
        printf("Visited:");
        for (int i = 0; i < graph.vertex_count; i++)
        {
            if (visited[i])
            {
                printf(" %c", 'A' + i);
            }
        }
        puts("");
    }
    print_paths(distance, previous, graph.vertex_count, graph.source);
}

void bellman_ford(struct Graph graph)
{
    int distance[10], previous_distance[10], previous[10];
    for (int i = 0; i < graph.vertex_count; i++)
    {
        distance[i] = INF;
        previous[i] = -1;
    }
    distance[graph.source] = 0;
    puts("=== BELLMAN-FORD / RIP (cost model) ===\nLEVEL 0 - INITIALIZATION");
    print_distances(distance, graph.vertex_count);
    for (int step = 1; step < graph.vertex_count; step++)
    {
        for (int i = 0; i < graph.vertex_count; i++)
        {
            previous_distance[i] = distance[i];
        }
        printf("\nLEVEL %d - ITERATION %d\n", step, step);
        for (int i = 0; i < graph.edge_count; i++)
        {
            int from = graph.edges[i][0], to = graph.edges[i][1], weight = graph.edges[i][2];
            printf("%c -> %c: ", 'A' + from, 'A' + to);
            if (previous_distance[from] == INF)
            {
                puts("Skipped (unreachable)");
                continue;
            }
            printf("%d + %d = %d", previous_distance[from], weight, previous_distance[from] + weight);
            if (previous_distance[from] + weight < distance[to])
            {
                distance[to] = previous_distance[from] + weight;
                previous[to] = from;
                puts(" (Updated)");
            }
            else
            {
                puts(" (No change)");
            }
        }
        print_distances(distance, graph.vertex_count);
    }
    for (int i = 0; i < graph.edge_count; i++)
    {
        int from = graph.edges[i][0], to = graph.edges[i][1];
        if (distance[from] != INF && distance[from] + graph.edges[i][2] < distance[to])
        {
            puts("Further relaxation possible");
            return;
        }
    }
    puts("Routing table converged.\nNegative cycle: Not detected (nonnegative link costs)\nFinal routing table:");
    print_paths(distance, previous, graph.vertex_count, graph.source);
}

int main(void)
{
    struct Graph graph;

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9316);
    address.sin_addr.s_addr = INADDR_ANY;
    if (sockfd < 0 || bind(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("bind");
        return 1;
    }

    puts("Waiting for sender...");
    int bytes_received = recvfrom(sockfd, &graph, sizeof(graph), 0, NULL, NULL);

    close(sockfd);
    if (bytes_received <= 0)
        return 1;
    if (bytes_received != sizeof(graph) || graph.vertex_count < 1 || graph.vertex_count > 10 ||
        graph.edge_count < 0 || graph.edge_count > 100 || graph.source < 0 ||
        graph.source >= graph.vertex_count)
        return 1;
    for (int i = 0; i < graph.edge_count; i++)
    {
        if (graph.edges[i][0] < 0 || graph.edges[i][0] >= graph.vertex_count || graph.edges[i][1] < 0 ||
            graph.edges[i][1] >= graph.vertex_count || graph.edges[i][2] < 0 ||
            graph.edges[i][2] > 10000)
            return 1;
    }
    bellman_ford(graph);
    dijkstra(graph);
    return 0;
}
