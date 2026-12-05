# LAST OUT server design: one State, many instances

Owner's brief (2026-12-03): one persistent **State** holds every permanent thing (progress, money, inventory, plots,
settlements, Sales Centers, economy, clans). Some places are **instanced** copies capped around 15-25 players. Solo
players go into any open copy; a **party always lands in the same copy**; a solo player who leaves and comes back may
land somewhere else. Ownership and economy never live in an instance.

## Pieces

| Piece | What it is | Where |
|---|---|---|
| **State service** | One process per server name in the browser (Cinder, Saltline). Owns all saved data and decides where everyone plays. | `ULOStateService` (`Source/LAST_OUT/Net/LOStateService.*`), started with `-LOStateService` on `L_State` |
| **State store** | Versioned documents: `profile/<key>`, `world/<State>`, `social`. Every write is compare-and-swap on a revision, done inside the one State process, so two instances can never overwrite each other. Files today, a database later (only the store class changes). | inside the State service |
| **Instance manager** | Registry of running instances: location, address, players, reservations, last heartbeat. Starts a new process when every copy is full, stops copies that stay empty, drops ones that stop answering. | inside the State service |
| **Matchmaker** | Answers "where does this player go?" (rules below) and reserves the seat. | inside the State service |
| **Instance** | A dedicated server running one location map. Registers with the State, heartbeats its player list every 2 s, reads and writes saved data only through the State. | `ALOGameMode` with `-LOState=host:port -LOLocation=<Id>` |
| **State client** | Small HTTP/JSON helper used by instances and by the main menu. | `Source/LAST_OUT/Net/LOStateClient.*` |

## Locations

| Location | Map | Kind | Cap | Notes |
|---|---|---|---|---|
| BlackPerch | L_BlackPerch | instanced hub (our "motel") | 24 | at least 1 always running |
| RavensGate | L_RavensGate_Slice | instanced city | 20 | at least 1; "Return as Settler" avoids the copy you robbed |
| Outskirts | L_Outskirts | one persistent copy per State | 64 | plots and territory; later split by district |

Caps, minimums and the empty timeout are settings, so they can be tuned without code.

## Matchmaking rules

1. **Party first.** If anyone in your party is already in (or reserved for) a copy of that location, you go there,
   even past the soft cap up to cap + party size.
2. **Room for the whole party.** Otherwise pick a copy with room for your whole party, so the rest can follow you.
3. **Fill, don't scatter.** Among copies with room, the fullest one wins, so copies stay lively and empty ones can close.
4. **Avoid.** A copy you just extracted from (or are leaving) is skipped for that trip.
5. **Start one.** If nothing fits, the State starts a new copy and answers "starting"; the caller asks again a moment later.
6. **Seat held.** The answer reserves a seat for 60 s, so two people cannot both take the last place.

## Travel (State <-> instance)

1. Player uses a travel board (or Return as Settler, or Join from the menu).
2. The instance asks the State: `POST /travel {key, location, avoid}`, and gets `{address, ticket}`.
3. The instance commits the profile to the State and releases its lease, then sends the client to the address.
4. The new instance opens the profile lease at the State. Nothing is carried in the travel URL except the key and ticket.
5. If the client never arrives, the seat reservation runs out after 60 s; the profile is already safe at the State.

## Storage and replication

- **State -> instance:** profile on login, social data every second (only when its revision changed), world data when
  the Outskirts copy opens. Instances keep a working copy and commit changes back right away.
- **Instance -> clients:** unchanged Unreal replication (player state, actors).
- **Instance -> State:** heartbeat (players), commits (compare-and-swap; a refused commit means the instance lost the
  lease and must not continue with that player).
- Money and items only change through the State's revision checks, so duplication across copies is not possible.

## Map structure (recommendation)

Separate levels per location, each copy its own dedicated server process. No seamless streaming between locations:
travel is a short load, which keeps copies independent and cheap to start and stop. Inside a big map (the city),
World Partition streaming is used for detail. This fits live dedicated servers: each location map ships as a server
build, and the State starts and stops them.

## Stages

1. State service with store, registry, matchmaker and process starting; instances register and heartbeat. (in progress)
2. Profiles, social and world data read and written through the State when `-LOState` is given (file stores stay for the
   old local test setup).
3. Travel boards, Return as Settler and the main menu Join go through the State; party cohesion.
4. Tests: party lands together, a full copy starts a new one, an empty copy closes, the old 53-step suite still passes.
5. Later: Sales Centers and economy documents, district shards of the Outskirts, a real database, login identity.
