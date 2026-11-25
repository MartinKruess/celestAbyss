"""Arrival times for the surface frost spreading sideways from grown ice veins."""
import heapq
import math


def freeze_surface(seeds, spacing=2.):
    # Multi-source propagation gives all the veins a single continuous surface.
    columns, rows = 121, 95
    count = columns * rows
    arrival = [math.inf] * count
    distance = [math.inf] * count
    points = [((i % columns - columns//2)*spacing, (i//columns - rows//2)*spacing)
              for i in range(count)]
    for x, y, time in seeds:
        col = round(x/spacing) + columns//2
        row = round(y/spacing) + rows//2
        if 0 <= col < columns and 0 <= row < rows:
            i = row*columns + col
            arrival[i] = min(arrival[i], max(.62, time + .25))
            distance[i] = 0.
    def propagate(field, timed):
        queue = [(v, i) for i, v in enumerate(field) if math.isfinite(v)]
        heapq.heapify(queue)
        while queue:
            value, i = heapq.heappop(queue)
            if value > field[i]:
                continue
            x, y = points[i]
            speed = 45 + 11*math.sin(.12*x+.08*y) + 9*math.cos(.16*y-.04*x) if timed else 1.
            row, col = divmod(i, columns)
            for dc, dr in ((-1,0),(1,0),(0,-1),(0,1),(-1,-1),(1,-1),(-1,1),(1,1)):
                if not (0 <= col+dc < columns and 0 <= row+dr < rows):
                    continue
                other = i + dc + dr*columns
                candidate = value + spacing*(1.4142 if dc and dr else 1.)/speed
                if candidate < field[other]:
                    field[other] = candidate
                    heapq.heappush(queue, (candidate, other))
    propagate(arrival, True)
    propagate(distance, False)
    surface = []
    for (x, y), time, gap in zip(points, arrival, distance):
        radius = math.hypot(x/94., y/64.)
        grain = .55*math.sin(.18*x+.12*y) + .45*math.cos(.21*y-.10*x)
        # A continuous interior with feathered frozen lobes around the outer veins.
        allowed = max((1-radius)*29 + grain*2, 5.3+2.6*grain)
        edge = min(1., max(0., (allowed-gap)/4))
        if gap > allowed and radius > .88+.035*grain:
            time = 4.  # outside the final frost line
        relief = max(0., 1-radius**1.6)*8 + edge*(1.3+.8*grain)
        relic = math.exp(-gap*.39)
        surface.append((x,y,relief,time,relic))
    return columns, rows, surface
