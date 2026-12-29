#include "characters/character.h"
#include "objects/object_table.h"
#include "player/player.h"

// What the search knows about a waypoint that it has reached.
struct RouteNode {
    short cost; // the length of the way to it
    u16 previous; // the waypoint before it
};

// What the search for a route keeps in the locked cache. Together the lists fill it: 16 KB.
struct RouteSearch {
    RouteEntry heap[732];
    RouteNode nodes[1632];
    u16 node_of[2000]; // by waypoint: its place in nodes
};

#define ROUTE_SEARCH ((RouteSearch *)0xe0000000) // in the locked cache

// A waypoint that the search for the nearest one has reached.
struct ReachedWaypoint {
    u16 waypoint;
    float distance; // the length of the way to it
};

// What that search keeps in the locked cache: a heap. The one with the shortest way is in place 1; place 0 stays below all others.
struct NearestSearch {
    ReachedWaypoint heap[2048];
};

#define NEAREST_SEARCH ((NearestSearch *)0xe0000000) // in the locked cache

// What RS_waypointsFindNets keeps in the locked cache.
struct NetSearch {
    u16 waiting[8192]; // the waypoints that have been reached, but not looked at
};

#define NET_SEARCH ((NetSearch *)0xe0000000) // in the locked cache

// What a search writes into search_state of a waypoint: waypoint_search_mark plus one of these. Each search has a higher mark, so what the ones before have
// written means nothing to it. When the mark would not fit into a byte any more, all states go back to 0, and it starts again.
enum {
    SEARCH_WAITING = 1, // the waypoint has been reached, but not looked at
    SEARCH_DONE = 2,
    SEARCH_MARK_STEP = 3, // how much higher the next mark is
    FIRST_SEARCH_MARK = 4,
    LAST_SEARCH_MARK = 252
};

// In waypoint_nets while RS_waypointsFindNets looks for the nets.
enum {
    NET_WAITING = 254, // the waypoint has been reached, but not looked at
    NET_UNKNOWN = 255
};

extern "C" {

void RS_waypointsFindNets();

// Sets up the waypoints at the start of a level: all are free, and one that is for neither side is for both. Then it makes the list of those from
// where a bot can jump, and finds out which ones are linked with each other.
void RS_waypointsInit()
{
    int i;
    LevelDataTable *table = level_data.table;
    ai_waypoints = table->waypoints;
    ai_waypoint_count = table->waypoint_count;
    ai_waypoint_paths = table->waypoint_paths;
    ai_waypoint_path_count = table->waypoint_path_count;
    waypoint_search_mark = 2;
    for (i = 0; i < MAX_WAYPOINT_LISTS; i++)
        net_waypoints[i] = 0;

    jump_waypoint_count = 0;
    for (i = 0; i < ai_waypoint_count; i++) {
        ai_waypoints[i].search_state = 0;
        RS_waypointReserve((u16)i, 1);
        if (!(ai_waypoints[i].flags & (WAYPOINT_SIDE_1 | WAYPOINT_SIDE_2)))
            ai_waypoints[i].flags |= WAYPOINT_SIDE_1 | WAYPOINT_SIDE_2;
        for (int link = 0; link < ai_waypoints[i].link_count; link++) {
            if (ai_waypoints[i].links[link].flags == WAYPOINT_LINK_JUMP) {
                jump_waypoint_count++;
                break;
            }
        }
    }

    if (!jump_waypoint_count)
        jump_waypoints = 0;
    else {
        jump_waypoints = (u16 *)RS_memAlloc(jump_waypoint_count * sizeof(u16), 0);
        int count = 0;
        for (i = 0; i < ai_waypoint_count; i++) {
            for (int link = 0; link < ai_waypoints[i].link_count; link++) {
                if (ai_waypoints[i].links[link].flags == WAYPOINT_LINK_JUMP) {
                    jump_waypoints[count++] = i;
                    break;
                }
            }
        }
    }

    if (ai_waypoint_count) {
        waypoint_nets = (unsigned char *)RS_memAlloc(ai_waypoint_count, 0);
        RS_waypointsFindNets();
    } else
        waypoint_nets = 0;
}

// Finds the shortest route between two waypoints (A*). It keeps its lists in the processor's locked cache. Lengths are whole numbers in it.
//
// place and rest: may be 0; what is distance away from the end, along the route. See character.h.
int RS_waypointFindRoute(int from, int to, u16 *route, int max_count, int flags, float distance, u16 *place, float *rest)
{
    if (from == to) {
        *route = to;
        if (place) {
            *place = to;
            *rest = 0.0f;
        }
        return 1;
    }
    if (waypoint_nets[from] != waypoint_nets[to])
        return 0;

    int i;
    if (waypoint_search_mark <= LAST_SEARCH_MARK - SEARCH_MARK_STEP) {
        waypoint_search_mark += SEARCH_MARK_STEP;
    } else {
        for (i = 0; i < ai_waypoint_count; i++)
            ai_waypoints[i].search_state = 0;
        waypoint_search_mark = FIRST_SEARCH_MARK;
    }

    u16 *node_of = ROUTE_SEARCH->node_of;
    RouteNode *nodes = ROUTE_SEARCH->nodes;
    int node_count = 0;
    LCQueueWait(0);
    int count = 0;
    ROUTE_SEARCH->heap[0].cost = 0;
    ROUTE_SEARCH->heap[0].waypoint = NO_WAYPOINT;
    ROUTE_SEARCH->heap[0].estimate = 0;
    ROUTE_SEARCH->heap[0].previous = NO_WAYPOINT;
    RS_waypointHeapAdd(ROUTE_SEARCH->heap, &count, from, from, 0, 0);
    node_of[from] = node_count;
    node_count++;

    while (count) {
        RouteEntry entry;
        RS_waypointHeapTake(ROUTE_SEARCH->heap, &count, &entry);
        if (entry.waypoint == to) {
            int waypoint = to;
            node_of[waypoint] = node_count;
            nodes[node_of[waypoint]].previous = entry.previous;
            int length = 0; // how many waypoints the route has, without the first one
            while (waypoint != from) {
                length++;
                waypoint = nodes[node_of[waypoint]].previous;
            }

            // Goes back from the end until it has gone distance.
            if (place) {
                float way = 0.0f;
                int whole_length = length;
                waypoint = entry.waypoint;
                for (; length > 0 && way <= distance; length--) {
                    int next = waypoint;
                    waypoint = nodes[node_of[next]].previous;
                    Waypoint *point = &ai_waypoints[waypoint];
                    for (i = 0; i < point->link_count; i++) {
                        if (point->links[i].waypoint == next)
                            break;
                    }
                    way += point->links[i].distance;
                }
                if (length <= 0) {
                    *place = from;
                    *route = from;
                    *rest = 0.0f;
                    return 1;
                }
                *place = waypoint;
                *rest = way - distance;
                length = whole_length;
            }

            // The route is known from its end: writes it from there, without what does not fit into max_count.
            waypoint = entry.waypoint;
            int skipped = length - max_count;
            if (skipped < 0)
                skipped = 0;
            route += length - skipped - 1;
            while (waypoint != from) {
                if (skipped == 0) {
                    *route = waypoint;
                    route--;
                } else
                    skipped--;
                waypoint = nodes[node_of[waypoint]].previous;
            }
            return 1;
        }

        Waypoint *waypoint = &ai_waypoints[entry.waypoint];
        for (i = 0; i < waypoint->link_count; i++) {
            int next = (u16)waypoint->links[i].waypoint;
            if ((ai_waypoints[next].flags & flags) != flags || ai_waypoints[next].search_state == waypoint_search_mark + SEARCH_DONE)
                continue;
            int cost = (int)waypoint->links[i].distance;
            cost += entry.cost;
            if (ai_waypoints[next].search_state == waypoint_search_mark + SEARCH_WAITING) {
                if (cost < nodes[node_of[next]].cost) {
                    nodes[node_of[next]].cost = cost;
                    RS_waypointHeapMoveUp(ROUTE_SEARCH->heap, count, next, entry.waypoint, cost);
                }
            } else {
                ai_waypoints[next].search_state = waypoint_search_mark + SEARCH_WAITING;
                node_of[next] = node_count++;
                nodes[node_of[next]].cost = cost;
                int estimate = (int)RS_vec3LargestDifference(&ai_waypoints[next].position, &ai_waypoints[to].position);
                RS_waypointHeapAdd(ROUTE_SEARCH->heap, &count, next, entry.waypoint, cost, estimate);
            }
        }
        nodes[node_of[entry.waypoint]].previous = entry.previous;
        ai_waypoints[entry.waypoint].search_state = waypoint_search_mark + SEARCH_DONE;
    }
    return 0;
}

// The search for a route: takes the waypoint with the lowest sum of cost and estimate out of the heap.
void RS_waypointHeapTake(RouteEntry *heap, int *count, RouteEntry *result)
{
    *result = heap[1];
    int last = *count;
    last--;
    *count = last;
    float sum = heap[last + 1].cost + heap[last + 1].estimate;
    int place = 1;
    while (place <= last >> 1) {
        int next = place << 1;
        if (next < last && heap[next].cost + heap[next].estimate > heap[next + 1].cost + heap[next + 1].estimate)
            next++;
        if (sum <= (float)(heap[next].cost + heap[next].estimate))
            break;
        heap[place] = heap[next];
        place = next;
    }
    heap[place] = heap[last + 1];
}

// Finds the nearest waypoint that has all of target_flags, by the length of the way along the links, over waypoints that have all of flags (Dijkstra). Returns
// NO_WAYPOINT if there is none. from can be the nearest one itself. The heap is in the processor's locked cache.
int RS_waypointFindNearestByRoute(int from, int target_flags, int flags)
{
    if (ai_waypoint_count == 0)
        return NO_WAYPOINT;
    LCQueueWait(0);
    ReachedWaypoint *heap = NEAREST_SEARCH->heap;
    int place;
    int count = 1;
    heap[0].distance = 0.0f;
    heap[1].waypoint = from;
    heap[1].distance = 0.0f;

    if (waypoint_search_mark <= LAST_SEARCH_MARK - SEARCH_MARK_STEP) {
        waypoint_search_mark += SEARCH_MARK_STEP;
    } else {
        for (place = 0; place < ai_waypoint_count; place++)
            ai_waypoints[place].search_state = 0;
        waypoint_search_mark = FIRST_SEARCH_MARK;
    }

    while (count > 0) {
        int nearest = heap[1].waypoint;
        Waypoint *waypoint = &ai_waypoints[nearest];
        waypoint->search_state = waypoint_search_mark + SEARCH_DONE;
        if ((waypoint->flags & target_flags) == target_flags)
            return nearest;

        // Takes the first one out of the heap.
        float nearest_distance = heap[1].distance;
        place = 1;
        float last_distance = heap[count].distance;
        count--;
        while (place <= count >> 1) {
            int child = place << 1;
            if (child + 1 <= count && heap[child + 1].distance < heap[child].distance)
                child++;
            if (last_distance > heap[child].distance) {
                heap[place] = heap[child];
                place = child;
            } else
                break;
        }
        heap[place] = heap[count + 1];

        for (int i = 0; i < waypoint->link_count; i++) {
            int next = (u16)waypoint->links[i].waypoint;
            if ((ai_waypoints[next].flags & flags) != flags || ai_waypoints[next].search_state == waypoint_search_mark + SEARCH_DONE)
                continue;
            float distance = nearest_distance + waypoint->links[i].distance;
            if (ai_waypoints[next].search_state == waypoint_search_mark + SEARCH_WAITING) {
                int found;
                for (found = 1; found <= count; found++) {
                    if (heap[found].waypoint == next)
                        break;
                }
                place = found;
                if (heap[place].distance <= distance)
                    continue;
                for (;;) {
                    int above = place >> 1;
                    if (heap[above].distance > distance) {
                        heap[place] = heap[above];
                        place = above;
                    } else
                        break;
                }
                heap[place].waypoint = next;
                heap[place].distance = distance;
            } else {
                ai_waypoints[next].search_state = waypoint_search_mark + SEARCH_WAITING;
                count++;
                place = count;
                for (;;) {
                    int above = place >> 1;
                    if (heap[above].distance > distance) {
                        heap[place] = heap[above];
                        place = above;
                    } else
                        break;
                }
                heap[place].waypoint = next;
                heap[place].distance = distance;
            }
        }
    }
    return NO_WAYPOINT;
}

// Finds out which waypoints are linked with each other: gives all waypoints of a net the same number in waypoint_nets. Those still to be
// looked at are in the processor's locked cache.
void RS_waypointsFindNets()
{
    if (!waypoint_nets)
        return;
    u16 waypoint;
    for (waypoint = 0; waypoint < ai_waypoint_count; waypoint++)
        waypoint_nets[waypoint] = NET_UNKNOWN;

    u16 *waiting = NET_SEARCH->waiting;
    LCQueueWait(0);
    u8 net = 0;
    for (waypoint = 0; waypoint < ai_waypoint_count; waypoint++) {
        if (waypoint_nets[waypoint] == NET_UNKNOWN) {
            waiting[0] = waypoint;
            int count = 1;
            while (count > 0) {
                count--;
                waypoint_nets[waiting[count]] = net;
                Waypoint *point = &ai_waypoints[waiting[count]];
                for (int i = 0; i < point->link_count; i++) {
                    int next = point->links[i].waypoint;
                    if (waypoint_nets[next] == NET_UNKNOWN) {
                        waypoint_nets[next] = NET_WAITING;
                        waiting[count] = next;
                        count++;
                    }
                }
            }
            net++;
        }
    }
}

// Makes the list of all waypoints in the same net as this one, if there is none yet, and returns its number. Returns 0 if there is no room for it.
int RS_waypointNetGet(int waypoint)
{
    int net = waypoint_nets[waypoint];
    for (int i = 0; i < MAX_WAYPOINT_LISTS; i++) {
        if (!net_waypoints[i]) {
            int count = 0;
            int j;
            for (j = 0; j < ai_waypoint_count; j++)
                if (waypoint_nets[j] == net)
                    count++;
            net_waypoints[i] = (u16 *)RS_memAlloc(count * sizeof(u16), 0);
            if (!net_waypoints[i])
                return 0;
            int place = 0;
            for (j = 0; j < ai_waypoint_count; j++)
                if (waypoint_nets[j] == net)
                    net_waypoints[i][place++] = j;
            net_waypoint_nets[i] = net;
            net_waypoint_counts[i] = count;
            return i;
        }
        if (net_waypoint_nets[i] == net)
            return i;
    }
    return 0;
}

// Chooses the free waypoint of a list (RS_waypointNetGet) that is nearest to the first player. If player_distance is above 0 it must not be nearer to him
// than that, and not behind him. Returns NO_WAYPOINT if there is none, or none that is nearer than waypoint, the one that the object has reserved already
// (unless that is too near to him itself).
int RS_waypointChooseNearPlayer(int list, int waypoint, float player_distance)
{
    int best = NO_WAYPOINT;
    float worst = 1000000.0f;
    R3Object *player = player_manager->RS_getObject(0);
    if (player) {
        const Transform &transform = player->transform;
        float best_distance;
        if (waypoint != NO_WAYPOINT) {
            Vec3 place;
            place = RS_waypointPosition(waypoint);
            best_distance = RS_vec3Distance(&player->transform.position, &place);
            if (player_distance > 0.0f && best_distance < player_distance)
                best_distance = worst;
        } else
            best_distance = worst;

        for (int i = 0; i < net_waypoint_counts[list]; i++) {
            int other = net_waypoints[list][i];
            if (!(ai_waypoints[other].flags & WAYPOINT_FREE))
                continue;
            Vec3 place;
            place = RS_waypointPosition(other);
            float distance = RS_vec3Distance(&transform.position, &place);
            if (player_distance > 0.0f) {
                Vec3 difference;
                if (distance < player_distance)
                    distance = worst;
                else {
                    difference.RS_setDifference(place, transform.position);
                    if (difference.RS_dot(transform.rotation[2]) < 0.0f)
                        distance = worst;
                }
            }
            if (distance < best_distance) {
                best_distance = distance;
                best = other;
            }
        }
    }
    return best;
}

// Frees what was worked out about the waypoints of a level.
void RS_waypointsFree()
{
    if (waypoint_nets)
        RS_memFree(waypoint_nets);
    if (jump_waypoints) {
        RS_memFree(jump_waypoints);
        jump_waypoints = 0;
    }
    for (int i = 0; i < MAX_WAYPOINT_LISTS; i++) {
        u16 *list = net_waypoints[i];
        if (list) {
            RS_memFree(list);
            net_waypoints[i] = 0;
        }
    }
}

// The search for a route: adds a waypoint to the heap of those that it still has to look at.
void RS_waypointHeapAdd(RouteEntry *heap, int *count, int waypoint, int previous, int cost, int estimate)
{
    float sum = cost + estimate;
    int place = ++*count;
    for (;;) {
        int above = place >> 1;
        if ((float)(heap[above].cost + heap[above].estimate) > sum) {
            heap[place] = heap[above];
            place = above;
        } else
            break;
    }
    heap[place].waypoint = waypoint;
    heap[place].previous = previous;
    heap[place].cost = cost;
    heap[place].estimate = estimate;
}

// The search for a route has found a shorter way to a waypoint that is in the heap already: the entry moves up.
void RS_waypointHeapMoveUp(RouteEntry *heap, int count, u16 waypoint, int previous, int cost)
{
    int place;
    for (place = 1; place <= count; place++) {
        if (heap[place].waypoint == waypoint)
            break;
    }
    RouteEntry entry;
    entry.estimate = heap[place].estimate;
    float sum = cost + entry.estimate;
    for (;;) {
        int above = place >> 1;
        if ((float)(heap[above].cost + heap[above].estimate) > sum) {
            heap[place] = heap[above];
            place = above;
        } else
            break;
    }
    heap[place].waypoint = waypoint;
    heap[place].previous = previous;
    heap[place].cost = cost;
    heap[place].estimate = entry.estimate;
}

// How far apart two places are at least: the biggest of the three differences. The search for a route uses it as an estimate.
float RS_vec3LargestDifference(const Vec3 *a, const Vec3 *b)
{
    float x = a->u.values[0] - b->u.values[0];
    float y = a->u.values[1] - b->u.values[1];
    float z = a->u.values[2] - b->u.values[2];
    x = __builtin_fabsf(x);
    y = __builtin_fabsf(y);
    z = __builtin_fabsf(z);
    float biggest;
    if (x > y) {
        if (x > z)
            biggest = x;
        else
            biggest = z;
    } else {
        if (y > z)
            biggest = y;
        else
            biggest = z;
    }
    return biggest;
}

// Finds the nearest waypoint that has all of the given flags and is less than max_distance away. NO_WAYPOINT: there is none.
u16 RS_waypointFindNearest(const Vec3 *position, int flags, float max_distance)
{
    if (!ai_waypoint_count)
        return NO_WAYPOINT;

    int nearest = NO_WAYPOINT;
    float nearest_distance = max_distance;
    for (int i = 0; i < ai_waypoint_count; i++) {
        if ((ai_waypoints[i].flags & flags) == flags) {
            u16 waypoint = i;
            float distance = RS_waypointDistance(position, waypoint);
            if (distance < nearest_distance) {
                nearest = waypoint;
                nearest_distance = distance;
            }
        }
    }
    return nearest;
}

// How far away a waypoint is.
float RS_waypointDistance(const Vec3 *position, int waypoint)
{
    const Waypoint *point = &ai_waypoints[waypoint];
    float x = point->position.u.values[0] - position->u.values[0];
    float y = point->position.u.values[1] - position->u.values[1];
    float z = point->position.u.values[2] - position->u.values[2];
    return RS_sqrt(x * x + y * y + z * z);
}

// Gives the place of a waypoint.
Vec3 RS_waypointGetPosition(int waypoint)
{
    const Waypoint *point = &ai_waypoints[waypoint];
    Vec3 position;
    position.u.values[0] = point->position.u.values[0];
    position.u.values[1] = point->position.u.values[1];
    position.u.values[2] = point->position.u.values[2];
    return position;
}

// Gives the flags of a waypoint.
int RS_waypointGetFlags(int waypoint)
{
    return ai_waypoints[waypoint].flags;
}

// Reserves a waypoint for an object, or frees it again (is_free).
void RS_waypointReserve(int waypoint, int is_free)
{
    Waypoint *point = &ai_waypoints[waypoint];
    if (is_free)
        point->flags |= WAYPOINT_FREE;
    else
        point->flags &= ~WAYPOINT_FREE;
}

// How far away the nearest waypoint is from where a bot can jump. Without any it is 100000.
float RS_waypointDistanceToJump(const Vec3 *position)
{
    float nearest_distance = 100000.0f;
    for (int i = 0; i < jump_waypoint_count; i++) {
        Vec3 waypoint_position;
        waypoint_position = RS_waypointPosition(jump_waypoints[i]);
        float distance = RS_vec3Distance(position, &waypoint_position);
        if (distance < nearest_distance)
            nearest_distance = distance;
    }
    return nearest_distance;
}

// Whether a link with all of the given flags leads from one waypoint to another.
int RS_waypointHasLink(int from, int to, int flags)
{
    for (int i = 0; i < ai_waypoints[from].link_count; i++) {
        if (ai_waypoints[from].links[i].waypoint == to && (ai_waypoints[from].links[i].flags & flags) == flags)
            return 1;
    }
    return 0;
}

}
