# DCLink mission planning contract

The version-2 mission format supports waypoint routes, ordered rules and
geographic behavior areas in the shared QGC and Maintenance library. The running
DCLink planner evaluates the saved revision. The IPC and MAVLink exchange stays
at protocol version 1.

## Ownership

DCLink owns the saved mission library, validation, revisions, and execution.
QGC and Maintenance use the same validated, revisioned SQLite mission library:

```text
QGC Plan view -- MAVLink --> running DCLink mission service --+
                                                            +--> SQLite library
Maintenance web server --> local DCLink filesystem helper ---+
```

Maintenance invokes the installed DCLink Python helper from its authenticated
web server, following its configuration-file helper pattern. It does not open a
runtime socket or require the DCLink process to be running. The helper and
runtime reuse DCLink's storage validation and transaction functions. Neither
frontend writes SQL or mission configuration files itself.
Saving a mission never starts or changes a flight.
Editing, importing, listing, loading, and saving do not require an autopilot.

The shared library supports named waypoint routes, multiple saved missions, and
rules that react to waypoint arrivals or progress along a leg. A rule can
require a current detection, aircraft presence inside a drawn area, or both.

## Mission document, identity, and limits

[mission.schema.json](mission.schema.json) defines the JSON mission content.
[examples/route.json](examples/route.json) is synthetic, not an operational route.

| Field | Contract |
| --- | --- |
| `schema_version` | Integer `2` for new and editable missions. |
| `name` | 1–80 Unicode code points, without control characters or leading/trailing whitespace. Names are labels, not identity. |
| `altitude_reference` | `relative_home`: metres above the admitted aircraft HOME altitude, not terrain clearance or height above the launch map point. |
| `waypoints` | Ordered list of 0–1000 waypoints. An empty mission is a saved draft and cannot execute. |
| Waypoint `id` | Lowercase UUIDv4, unique within this mission and stable through coordinate edits and reordering. |
| `latitude_deg`, `longitude_deg` | WGS84 degrees in [-90, 90] and [-180, 180]. Zero is valid. |
| `altitude_m` | Finite JSON number in metres relative to HOME. Execution checks configured flight limits separately. |
| `acceptance_radius_m` | Finite positive metres for that waypoint. The editor initially offers 30 m and exposes the value. |
| `rules` | Ordered list of 0–16 rules. An empty list gives normal waypoint navigation. |
| `areas` | Ordered list of 0–8 geographic behavior areas. |
| `settings` | Optional nonempty object containing `area_gps_max_age_s`, `finish_action`, `navigation_backend`, or `aircraft_profile`. GPS age is a whole number of seconds from 0 to 2147483647. Omission or 0 disables the additional GPS check. The finish action is `hold` (default), `rtl`, or `waypoint_one_hold`. The navigation backend is `mavlink` (default) or `myggnav`. The aircraft profile is `auto` (default), `px4_copter`, or `ardupilot_plane`. |
| `repeat_sections` | Optional array of inclusive waypoint ranges. Each stores `first_waypoint_id`, `last_waypoint_id` and `passes` (2–500 total, including the first). |

The fields above are required except for `settings` and `repeat_sections`. Unknown fields, duplicate JSON object keys,
non-finite numbers, and unsupported versions are invalid on save. The schema
validates structure. The service also checks unique waypoint, rule and area IDs,
waypoint and area references, polygon geometry, command compatibility, the wait
budget, and a maximum encoded document size of 262144 UTF-8 bytes.
The same limits apply to IPC and MAVLink. No production JSON Schema dependency
is required: each implementation may validate these rules with existing tools.

A saved record is an envelope, separate from editable content:

```json
{
  "mission_id": "44444444-4444-4444-8444-444444444444",
  "revision": 1,
  "mission": {
    "schema_version": 2,
    "name": "Example",
    "altitude_reference": "relative_home",
    "waypoints": [],
    "rules": [],
    "areas": []
  }
}
```

DCLink assigns the mission UUIDv4 and revision 1 on create. Revisions are positive
uint32 values, increase on every successful update, and never wrap. Identity is
scoped to the selected DCLink service; identical labels do not merge missions.
Clients distinguish duplicate labels with a short ID in the picker when needed.
Waypoint, rule and area IDs are scoped to their mission and may be retained
when making a copy.
At revision exhaustion, reject updates with `busy` and reason
`revision_exhausted`; the operator can save a copy with a new identity.

Updates replace the complete mission content atomically and require the exact
current `expected_revision`. Only a successful committed save changes the record
or revision. A failed validation, transfer, or conflict leaves the record intact.
Use one serialized service mutation path for both adapters. Storage replacement
must be durable before reporting success. A reader sees a complete saved record.

Other schema versions, including version 1, may be read and inspected as
unsupported library entries. Editing or starting a mission requires version 2.

## Shared service operations

Runtime IPC and MAVLink use the following logical request and result envelopes.
The IPC adapter maps them onto its existing request/response envelope; MAVLink
maps them onto addressed requests and bounded data transfers. Maintenance uses
the separate local-helper identity profile below with the same mission schema
and supported storage operations.

```json
{
  "client_id": "55555555-5555-4555-8555-555555555555",
  "request_id": "66666666-6666-4666-8666-666666666666",
  "service_session": "77777777-7777-4777-8777-777777777777",
  "action": "missions.get",
  "payload": {
    "mission_id": "44444444-4444-4444-8444-444444444444"
  }
}
```

UUIDs above are synthetic. `client_id` identifies one client process session
and survives its transport reconnects; it is not authentication.
`request_id` identifies one logical operation, independent of command request IDs.

| Action | Payload | Successful result data |
| --- | --- | --- |
| `missions.capabilities` | Empty; the discovery request omits `service_session`. | Session, versions, supported operations, features, limits, readiness, and the mission command catalog when supported. |
| `missions.list` | Optional opaque `cursor`, `limit` from 1 to 50 (default 50). | `items` of `{mission_id, revision, name, schema_version, waypoint_count}` with optional `detection_models`, `next_cursor` or null. |
| `missions.get` | `mission_id`. | Latest complete saved record. |
| `missions.create` | `mission` content. | `{mission_id, revision: 1}`. |
| `missions.update` | `mission_id`, `expected_revision`, complete `mission`. | `{mission_id, revision}` for the committed content. |
| `missions.delete` | `mission_id`, `expected_revision`. | Deleted ID and revision. An admitted run retains its own snapshot. |
| `missions.import_route` | `name`, optional positive `acceptance_radius_m`. | `{mission_id, revision: 1}` for a one-time import of DCLink's stored route. |
| `missions.detection_catalog` | Empty. | `{model, classes}` for selecting named detection conditions. |
| `missions.list_behaviors` | Empty. | `items` of `{behavior_id, name, waypoint_only}`. |
| `missions.get_behavior` | `behavior_id`. | `{behavior_id, name, actions}`. |
| `missions.create_behavior` | `name`, `actions`. | `{behavior_id, name, actions}`. |
| `missions.delete_behavior` | `behavior_id`. | `{behavior_id}`. |
| `missions.start` | `mission_id`, exact saved `revision`, and `vehicle_system_id` (1–255). | `{run}` with a new run ID and queued state, pending runtime admission. |
| `missions.resume_preview` | Stopped `run_id`, `mission_id`, `revision`, `vehicle_system_id`, and `mode` (`next`, `last`, or `closest`). | Reviewed visit and waypoint numbers, rejoin coordinates, skipped visits, and optional pass numbers. Read only. |
| `missions.resume` | Same as preview, plus the reviewed `visit_number`. | `{run}` with a new queued run ID and `resume_run_id` identifying its source. |
| `missions.run_status` | Empty. | `{fresh, execution, run}`. Latest run on this runtime boot or null, plus current start readiness. |
| `missions.run_history` | Exact `run_id` (UUIDv4). | `{run_id, omitted, events}`. The latest run's recent rule decisions. |
| `missions.cancel` | Exact `run_id`. | `{run}` with cancellation requested, or the retained state of that cancellation. |

Rename is an update of `name`. Duplicate/Save as copy is a create using the draft
content and a chosen name. There is no mutable service-wide selected mission.

Import reads the fixed route source owned by DCLink; clients cannot supply a
filesystem path. It accepts only representable HOME-relative waypoint records
and preserves each positive stored radius. Zero or missing radii require the
explicit supplied radius. Unsupported commands, frames, holds, yaw, pass radii,
or continuation behavior reject the whole import. The source file is preserved.
The import marker and mission commit together; another import returns `conflict`
with `reason: "route_already_imported"` and the original `mission_id`. The marker
survives restarts and deletion of that mission. Import never changes execution.

List cursors bind a consistent catalog generation and stable mission-ID order.
If another client changes the catalog between pages, the service returns
`conflict`; the client restarts the list rather than mixing generations.
The read limit bounds each page, not the number of saved missions.

Every result echoes `client_id`, `request_id`, `service_session`, and `action`,
and includes `result` plus `data`. Result codes are `ok`, `not_found`,
`invalid_value`, `unsupported`, `conflict`, `busy`, `stale_session`, and `error`.
Validation failures include `{path, message}` entries using JSON Pointer paths.
A revision conflict includes `current_revision`; it never returns success for
an overwritten edit. A storage failure reports `error` without claiming a save.
Mission content is capped at 262144 bytes; a complete logical result is capped
at 264192 bytes to allow its identity and revision envelope. Limit validation
details to fit and set `data.errors_truncated` when some errors are omitted.
Discovery returns the current `service_session` because its request has none.
A `stale_session` response echoes the requested session for correlation and
includes `data.current_service_session`; clients rediscover rather than treating
that response as a successful operation in the new session.

Capabilities return `protocol_version: 1`, `schema_versions: [2]`, the current
supported `operations`, and the features `waypoint_routes` and `waypoint_rules`.
`mission_detection_rules` advertises support for the optional condition and
`leg_progress` trigger within version 2. Clients require this feature to save
documents using either addition. `mission_behavior_areas` advertises support
for area definitions, rule references, and area status. Clients require it to
save any document with areas or rules that reference them.
`mission_settings` advertises support for the optional mission settings object.
Clients require it to save or retry a mutation containing `settings`.
`mission_finish_actions` is required for a mutation containing
`settings.finish_action`.
`mission_aircraft_profile` advertises support for saving
`settings.aircraft_profile`, including through the offline local helper.
An editor can retain the choice in a draft before discovering support.
`mission_repeat_sections` advertises the repeat section array and optional
run progress fields. Clients require it to save or retry a mutation containing
`repeat_sections`.
`mission_command_steps` advertises the `command` step and adds a
`mission_commands` array of `{id, label}` to capability discovery. `id` is the
canonical saved command ID and `label` is the pilot-facing name. The catalog is
available for planning without an autopilot and is independent of start
readiness. Editors populate their command choices from this catalog. Saving or
retrying a write with command steps, including Save as copy, requires the
feature and each referenced command in the current catalog. DCLink validates
each command against its mission catalog when accepting the document. Earlier
version 2 documents remain valid.

`mission_plane_commands` is an optional discovery object keyed by command ID.
Each value contains `label`, `settings`, and `timeout_s`. Its settings and
timeout use the same descriptors as `mission_command_settings`. The existing
`mission_commands` and `mission_command_settings` entries carry Copter commands.
Both catalogs are available through the runtime and local library helper.
Editors use the saved aircraft profile to filter choices and retain previously
saved steps for review after a profile change.

| Plane command | Waypoint-arrival behavior |
| --- | --- |
| `plane/orbit_waypoint` | Remain in the autopilot's Guided orbit for `DURATION_S` whole seconds (default 15) inside the waypoint's acceptance radius and at its active altitude. `timeout_s` allows additional time to establish the orbit. |
| `plane/change_altitude` | Add signed `STEP_M` (default +10 m) to the waypoint's saved relative-home altitude and confirm arrival there. The waypoint remains the orbit center. `timeout_s` limits time to reach the changed altitude. |

Plane commands run only on waypoint arrival. After a step completes, the
planner continues the rule sequence and then follows the next saved waypoint.
Auto resolves the actual aircraft at Start. An incompatible command causes
`mission_command_aircraft_mismatch` with the connected `aircraft_profile`,
`command_id`, `rule_number`, and `action_index` before guidance starts.

The operation list advertises `missions.detection_catalog` and the behavior
library operations when available. Editors use the catalog capability to save
named conditions, and use behavior operations for reusable sequences. A rule
and its saved steps remain ordinary mission content.

`mission_observation_actions` advertises support for `mark_sighting`,
`capture_image`, and `observe` in rules and reusable sequences.
The service advertises `max_document_bytes: 262144`, `max_waypoints: 1000`,
`max_name_characters: 80`, `max_list_page: 50`, and a MAVLink `max_chunk_bytes`
no greater than 160.
IPC additionally reports `max_result_bytes: 264192` and the bounded
`max_session_mutations`. The IPC-only delivery advertises `transports: ["ipc"]`
and omits MAVLink chunk support. `stored_route_import` advertises the explicit
import operation. Execution capabilities contain `supported`, `ready`,
`reason` and, when supported, `vehicle_system_id`. Execution operations are
advertised independently of library
operations. Unimplemented features are omitted. Clients never infer support
from a connection, a vehicle heartbeat, or the presence of a schema file.

### Concurrency, retries, and reconnects

DCLink issues a random UUIDv4 `service_session` at service start. All operations
after discovery target that session. The service checks this before admitting a
request; old-session requests receive `stale_session` without mutation. Clients
correlate replies with endpoint, source, session, client, request, and action.

Within a service session, repeat mutation requests with the same identity and
identical content return the retained result, including the original assigned
mission ID. Different content under a retained request ID is invalid. Retain
completed mutation identities for the entire session; use a bounded cache and
reject new mutations with `busy` when full instead of evicting replay protection.
Pending identical requests join the same operation and cannot commit twice.
Cancel instead uses the run ID as its idempotence boundary. A repeat can only
read or request cancellation of that same run.

Read requests can retry. A library mutation can retry with its original identity
while the service session is unchanged. A client timeout means outcome unknown,
not failure: retain the draft and identity while reconciling the result. After
a service-session change, refresh the library and require an operator decision
before sending an uncertain mutation as a new operation. Never replay a pending
save or execution request automatically across a service restart.

Conflicts present **Reload** or **Save as copy**. Preserve local work until the
operator chooses; do not merge route edits or overwrite another revision
automatically. A new local draft may have no endpoint, mission ID, or base
revision until the operator explicitly selects a destination. A loaded draft
retains its endpoint, mission ID, and saved base revision. A copy has no saved
identity/base revision and is created only on Save. Switching aircraft or
service must not silently send a bound draft to another destination.

## MAVLink mapping for the transfer phase

The [MAVLink transport profile](mavlink.md) defines exact layouts, identities,
exchange stages, integrity, limits and retry behavior for the three implemented
message families in `dclink_mavlink_dialect.xml`. Existing status, commands,
parameters and target-view messages retain their layouts. Mission identity and
content are not encoded in command names.

| Family | Purpose |
| --- | --- |
| `DCLINK_MISSION_REQUEST` | Discovery, service operation, transfer stage, read offset, or abort. |
| `DCLINK_MISSION_RESULT` | Correlated outcome, metadata, transfer descriptor, or acknowledged offset. |
| `DCLINK_MISSION_DATA` | Explicit-length bytes at an offset in a bounded transfer. |

Execution operations are logical requests over the same addressed exchange.
They are advertised by a service with a running planner.

Requests and replies carry destination system/component fields and service,
client, and request identities. MAVLink routing uses unique source identities
and the selected endpoint. Reject broadcasts for mutations and ignore messages
addressed to another peer. Replies from another service cannot replace a draft.
These routing identities do not replace existing transport access controls.

Encode mission content as strict UTF-8 JSON; transfer exact bytes without
compression. A descriptor binds a random transfer ID, operation identity,
mission ID/revision where applicable, byte length, and SHA-256 digest. The digest
checks complete transfer integrity; it is not authentication or authorization.
The server snapshot used for a download remains fixed for that transfer.
Structured result bodies that exceed a result packet, including catalog pages,
capabilities, and validation details, use the same bounded download mechanism.

Use a simple bounded, stop-and-wait exchange first:

1. Begin a read or staged write and receive its descriptor. A staged write binds
   create/update, the logical request identity, and the expected saved revision.
2. Transfer at most the advertised chunk size per exchange. Chunks specify offset
   and actual byte length, including trailing zero bytes. Acknowledge the next
   expected offset. Repeated identical chunks are harmless; conflicting bytes or
   invalid ranges fail the transfer. Correlate each exchange with its stage and
   offset so a delayed acknowledgement cannot advance the wrong chunk.
3. Commit a write only after exact length, digest, schema, semantic validation,
   and a fresh expected-revision check. A competing save during upload produces
   a conflict at commit. Only then invoke the shared create/update operation.
4. Abort or expire incomplete transfers without modifying saved content. Retain
   completed mutation results so repeating begin/commit returns the same outcome.

Allow one upload and one download per client, with service-wide bounded staging
and explicit `busy` responses. Expire an idle transfer after 30 seconds. Initial
clients use a 2-second exchange timeout and at most three resends of the same
exchange while the service session is unchanged. Timeout ends the transfer UI;
a timed-out commit remains uncertain and is reconciled as described above.
Background transfer work yields to command/status traffic and the runtime loop.

The transport profile is authoritative for its packet stages and bounds.
Consumers generate their language bindings from the same pinned definitions.

## Maintenance local-helper profile

Maintenance invokes `python -B -m src.tools.mission_library` from the selected
DCLink installation. One bounded strict UTF-8 JSON object arrives on stdin and
one correlated JSON object is returned on stdout. The helper opens only the
mission library; it does not start DCLink, connect to a vehicle, or use IPC.

| Request field | Meaning |
| --- | --- |
| `action`, `payload` | The storage operation and its payload from the shared operation table. |
| `client_id`, `request_id` | Lowercase UUIDv4 identities retained for an explicit retry. |
| `library_id` | Stable SQLite-library UUID, omitted only for capabilities discovery. |

Capabilities advertise `transports: ["local_helper"]` and the six operations
capabilities, list, get, create, update and delete, with `schema_versions: [2]`
and the `waypoint_rules`, `mission_detection_rules`, `mission_behavior_areas`
and `mission_command_steps` editing features. The helper advertises the shared
`mission_commands` catalog and `mission_settings` capability. It validates and
stores rules, areas and settings. The running planner applies them during a run.
The response echoes action, client/request IDs, `library_id`, `result` and
`data`. Input is limited to 270336 bytes and logical output to 264192 bytes.
A replaced library with a different identity returns `stale_library` and its
current ID without admitting the write.
`library_id` identifies stored data and survives process restarts; it is separate
from the runtime boot's `service_session` and is not a MAVLink field.

The default library is `<installed DCLink>/config/mission-library.sqlite3`.
It contains named mission documents, revisions, catalog generation, the stable
library identity and compact helper mutation receipts. The helper commits the
mutation and its receipt in one SQLite transaction. Repeating an identical
client/request identity returns that retained result across helper or runtime
restarts; different content under the same identity is rejected. A missing reply
requires an explicit original-request retry or operator review, never automatic
creation of another mission. Runtime MAVLink/IPC retain their boot-scoped replay
rules above.

SQLite serializes helper and runtime writes and checks the expected revision in
the write transaction. A successful save reply follows commit; there is no
shutdown-time mission flush. A concurrent edit produces a conflict and leaves
the losing draft intact. QGC sees helper changes on its next read/Refresh, and
Maintenance sees QGC changes on its next read. Refreshing does not replace local
draft content; Reload requires an explicit discard decision.

QGC retains its drafts in its application-data file; Maintenance retains drafts
and pending identities in browser storage. These are local working copies,
separate from the onboard saved library. Stopping DCLink preserves committed
missions. Maintenance can continue editing while the runtime is stopped if
WebMenu and the computer remain available; QGC remote requests require DCLink
to be running. Neither client automatically starts a mission after reconnection.

## Execution

Start checks the requested revision against one SQLite read snapshot. If a save
committed first, Start returns `conflict` and the current revision. A later save
or deletion changes the library while the run keeps its original route and name.
Start is retained under the boot-scoped mutation identity. A repeated Start with
that identity returns the original acceptance and can never launch a second run.

DCLink queues one run at a time and rechecks readiness on the runtime thread.
It selects the profile using the confirmed autopilot and airframe of the
requested system ID. A saved explicit profile must match. Both profiles
require an already armed, airborne aircraft with fresh heartbeat, airborne
state, HOME and global position and normal runtime safety admission.
Every waypoint must be within the configured HOME-relative altitude limits
and above zero.

| Profile | Start modes | Execution |
| --- | --- | --- |
| `px4_copter` | Hold (MAVLink mode LOITER) or Position | PX4 Offboard, with the existing Copter mission actions and finishes. |
| `ardupilot_plane` | Loiter or Guided | ArduPlane Guided waypoints with the MAVLink navigation backend, repeats, messages, and Plane custom commands. The default `hold` finish and Cancel hand off to confirmed Loiter. |

Plane rejects MyGGNav, other finish actions, unsupported steps, and routes
with no-fly areas before guidance starts. Continue is available for
eligible Copter runs. `mission_aircraft_mismatch` identifies an incompatible
saved choice and includes `expected_profile` and `aircraft_profile`.
Start supplies no automatic arming, takeoff or landing.

Run reports contain `run_id`, `start_request_id`, `mission_id`, `revision`,
`name`, `vehicle_system_id`, `state`, `waypoint_id` (null after the last point),
`waypoints_reached`, `waypoint_count` and `reason`. States are `queued`,
`starting`, `running`, `stopping`, `completed`, `canceled`, `rejected`,
`interrupted` and `failed`. The latest report is kept in memory for this boot.
An absent report for an expected run, a stale session, or `fresh: false` means
the client should treat that run's state as unknown.
The run contains the resolved `aircraft_profile` when supplied. Readiness
may include the resolved profile once the runtime has admitted an aircraft.

An eligible canceled or pilot-interrupted run reports `resumable: true`. The
checkpoint is in memory for the latest run. Continuation requires the same
saved revision, aircraft and HOME and ordinary runtime admission. It starts
only on explicit confirmation. Review `visit_number`, `waypoint_number`,
`skipped_visits`, the target coordinates and optional `pass_number` and
`passes` before committing. A different target at confirmation returns
`resume_target_changed`. The request receipt prevents duplicate launch.
The direct rejoin carries no leg rules. Resolved rules are not replayed at a
revisited waypoint or on an interrupted leg. Unfinished actions are abandoned.
On the new run the visit cursor includes any visits skipped by the rejoin.

A route with repeats reports total visits in `waypoint_count` and completed
visits in `waypoints_reached`. It also reports `route_waypoint_count`, the
number of saved waypoints, and `route_waypoint_number`, the one-based number
of the current visit's waypoint while one remains. Inside a repeated range,
`repeat` carries one-based `first_waypoint`, `last_waypoint`, `pass` and
`passes`. Rule history uses the saved waypoint numbers.

### Repeat sections

The first endpoint must precede the last. Sections may be adjacent and cannot
overlap or share an endpoint. After a pass DCLink travels directly from the
last waypoint back to the first, until the selected total number of passes
is reached. A route can have up to 1000 visits including repeats.
Waypoint and forward-leg rules inside the section are evaluated on each pass.
The return leg has no leg rules. The 300-second wait and loiter budget counts
every planned pass. Observation results on repeated routes carry a one-based
`visit_number`, and saved filenames include `-v<visit_number>` before their
extension. Cancel uses the normal confirmed Hold handoff on any pass.

The planner uses the aircraft's existing external-control and Hold lifecycle.
Progress requires fresh feedback inside each waypoint's horizontal acceptance
radius and within 2 m vertically. The final waypoint’s rules run before the
finish action. Hold is the default. `waypoint_one_hold` flies directly to the
first waypoint at its saved altitude and then requests Hold. It adds no route
visits and runs no rules on the return. While in transit, the run is
`running` with reason `mission_returning_to_waypoint_one`.
`rtl` requests native Return mode and reports `running` with reason
`mission_rtl_pending` while waiting for a post-request heartbeat confirming
Return. On confirmed handoff the run is `completed` with reason
`mission_rtl_confirmed`. The autopilot owns subsequent navigation and landing.
If Return is unconfirmed after six seconds, the run requests Hold and reports
`mission_rtl_unconfirmed`. Cancel takes precedence while the finish action is
pending.

Cancel targets one run and is safe to repeat for that run. It can
cancel a queued start or request the usual confirmed Hold handoff. `stopping`
is pending. The planner reports `completed` or an in-flight `canceled` after
the applicable confirmed handoff. The operator controls are Start, status and Cancel. The
planner resumes the route automatically after a successful command step.

### Recent rule decisions

A runtime with execution can advertise `missions.run_history` in its operations.
Read it on demand for the run ID obtained from status or Start. The request
accepts the exact UUIDv4 of the latest run, whether active or finished. A missing
run or a different ID returns `not_found` with `reason: "run_not_found"`. Each
reply reads the same boot-scoped runtime as status. A newer run or DCLink restart
replaces or clears this history. Regular status replies stay small, and the
history read leaves execution and the saved library untouched.

On success, `events` holds the latest eight resolved decisions in chronological
order. `omitted` is the nonnegative integer count of earlier entries evicted
from this run. A run with no resolved checks returns an empty list and zero
omitted entries. Fields use the admitted mission revision even if the library
changes while it runs.

| Event field | Meaning |
| --- | --- |
| `elapsed_s` | Whole monotonic seconds elapsed in the run, from 0 to 4294967295. |
| `rule_number` | The rule's saved order, numbered from 1 to 16. |
| `trigger` | `waypoint_reached`, `leg_started`, or `leg_progress`. |
| `waypoint_number` | 1–1000. The arrival waypoint for `waypoint_reached` or the origin waypoint for a leg. The destination of a leg is the next waypoint. |
| `outcome` | `matched` when selected for execution, or `skipped` when the rule's check finishes without selecting it. |
| `reason` | A stable explanation code from the table below. |
| `percent` | Optional integer from 0 to 100. Included for a leg percentage rule and omitted for Anywhere. |
| `area_name` | Optional saved name of the rule's area condition, using the mission area label bounds. |
| `class_id` | Optional exact class from the rule's detection condition, from 0 to 32767. Omitted for a rule that accepts any detection. |
| `class_label` | Optional label from a named detection condition. Use it as the display name for the accompanying `class_id`. |

| Outcome | Reasons |
| --- | --- |
| `matched` | `no_conditions`, `detection_matched`, `area_matched`, `detection_and_area_matched`. |
| `skipped` | `outside_area`, `no_recent_area_gps` (no recent valid GPS report from the admitted autopilot), `no_detection` (no fresh classified detection), `class_not_detected` (other classes only), `progress_not_reached` (the leg ended before the specified percentage was observed). |

Waypoint, leg-start, and percentage rules report their one-shot decision.
An Anywhere rule reports its first match or a single skip when the leg ends.
Intermediate unmatched samples and checks the aircraft never got to evaluate
produce no entries. A match records that the step sequence was selected. Use
the run's status and current step to see whether execution finished or stopped.

## Waypoint and leg rules

Each rule has a lowercase UUIDv4 `id`, one `trigger`, and an ordered `actions`
list of one to four steps. Optional `condition` and `area_id` fields limit when
the rule can run. After the last step, the route continues.

| When | Trigger fields | Runs at |
| --- | --- | --- |
| Reaching a waypoint | `type: "waypoint_reached"`, `waypoint_id` | Confirmed arrival at the named waypoint, using normal mission progress checks. |
| Starting a leg | `type: "leg_started"`, `from_waypoint_id`, `to_waypoint_id` | Transition to the next waypoint after the previous waypoint and its rules finish. |
| Anywhere on a leg | `type: "leg_progress"`, `from_waypoint_id`, `to_waypoint_id`, `position: {"type":"anywhere"}` | First eligible point on the active leg, including an accepted arrival at its end. Evaluates any saved conditions until the first match. |
| At a percentage of a leg | `type: "leg_progress"`, `from_waypoint_id`, `to_waypoint_id`, `position: {"type":"percent","percent":50}` | First time a fresh aircraft position reaches or crosses the specified whole percentage from 0 to 100. |

References use stable waypoint IDs. Both leg IDs must be consecutive in route
order. Moving a point keeps its ID. Removing a referenced point or breaking a
leg requires fixing its rules before saving.

Leg progress is relative to the straight horizontal segment between the saved
waypoints, calculated by projecting the aircraft position along that segment.
0% is the first fresh sample after steering toward the next waypoint begins.
100% is confirmed arrival under the normal waypoint checks. A leg can finish
inside its arrival radius before reaching an interior percentage. An interior
percentage that was never observed is skipped. A leg with coincident horizontal
endpoints can reach 0% and 100% and can use Anywhere.

The first sample at or beyond a percentage is its only check in that run.
If its conditions fail at that sample, the rule is skipped for that run.
Anywhere checks each eligible sample until it matches once or the leg ends.

Set `condition: {"type":"detection_present"}` to require any fresh, active
classified detection reported to DCLink. Add `class_id` to match an exact
integer class ID from the camera model, from 0 to 32767. While a mission uses
conditions, DCLink polls its configured DigiView for a complete classified
detection snapshot. A detection is fresh for at most 1.5 seconds. Empty reports
clear presence. The route continues while a rule waits for a match.

For a named class, save `model` and `class_label` with `class_id` in the same
condition. `model` is the DigiView scan preset name, with a UTF-8 length of
1–15 bytes. `class_label` is a clean label of 1–128 Unicode scalar values.
`missions.detection_catalog` returns the available preset in `model` and its
ordered `{class_id, label}` entries in `classes`. Use the returned zero-based
ID directly. DCLink reads names from the existing DigiView configuration and
converts its one-based `ID:name` entries. When no preset can be identified,
`model` is `null`. A preset without usable names has an empty `classes` list.
Maintenance uses the configured preset for offline editing.

Mission summaries include `detection_models` for revisions with named
conditions. When a fresh camera reply is available, the execution status
includes `detection_model`. Before queueing a run, DCLink requires the reported
preset and stored class mapping to match each saved named condition. A failed
check returns `detection_model_unavailable`, `detection_model_mismatch`, or
`detection_class_mismatch`. A condition with only a numeric class ID or with any
detection uses the ordinary detection rules above.

### Reusable sequences

QGC and Maintenance share a library of up to 32 sequences in DCLink's local
SQLite database. A behavior has a UUIDv4 `behavior_id`, a clean name of 1–48
Unicode scalar values, and one to four ordered mission actions. Names are
unique ignoring case. A sequence with a wait is `waypoint_only`. The same
action and command validation applies when storing a sequence and when saving
it in a rule.

An editor loads a sequence by ID and copies its actions into the selected
draft rule. Saving the mission commits those actions as part of its revision.
Deleting a library sequence leaves the copied actions available in saved
missions and drafts. Behavior create and delete are mutation operations and
use the same request receipt rules as mission saves.

Set `area_id` to the ID of a saved area to require the aircraft's current
horizontal position to be inside it. This combines with a detection condition
when both are present. Waypoint arrival, leg start and percentage rules check
both conditions once at their event. A wait that starts after a match continues
for its saved duration if the aircraft drifts outside the area. The original
Cancel, telemetry checks and safety handoff still apply.

With positive `settings.area_gps_max_age_s`, an area condition also requires a
GPS report received within that age from the admitted autopilot with a 3D fix
or better. The navigation position still determines polygon membership. A
missing or stale report leaves the area condition unmatched. An anywhere-on-leg
rule keeps checking while that leg is active.

| Step | Action fields | Behavior |
| --- | --- | --- |
| Notify | `type: "notify"`, `text` | Record an operator message and continue to the next step. Text is 1–100 Unicode scalar values without surrounding whitespace, edge BOMs, or C0/C1 control characters. |
| Wait at waypoint | `type: "wait"`, `duration_s` | Keep the reached waypoint as the current navigation target for 1–60 whole seconds, then continue to the next step. Available only on waypoint arrival. |
| Run compatible command | `type: "command"`, `command_id`, optional `heading_deg` for `copter/rotate_heading` | Pause route progress, run the selected command within the saved mission, then continue to the next step on success. Available at waypoint and leg triggers. |
| Mark sighting | `type: "mark_sighting"` | Save the aircraft's position at the sighting as an onboard JSON record. A named rule includes its saved class label. |
| Capture image | `type: "capture_image"` | Hold the current position while saving one decoded JPEG from the onboard DigiView stream. |
| Loiter here | `type: "observe"`, `duration_s` | Hold the position where this step starts for 1–60 whole seconds, then continue. |

Rules that become eligible together run in saved order. Each rule runs at most
once per applicable visit, with a combined wait and loiter budget of at most
300 seconds per mission. For example, an arrival rule can notify, wait five seconds, and
notify again before the next leg begins. Wait uses the same aircraft ownership
and readiness checks as normal route motion. Cancel and safety handoff apply
during the wait and any command step.

Command IDs contain up to 64 characters. Use lowercase slash-separated
segments that start with a letter and continue with letters, ASCII digits, or
underscores. **Turn to heading** (`copter/rotate_heading`) accepts an optional
`heading_deg` from 0 to 359 whole degrees clockwise from
north. Omission defaults to 0. **Face north** (`copter/rotate_north`) takes
no arguments. Both hold the current captured position and altitude
while turning. The mission retains movement ownership and normal flight
eligibility checks. The step has a 20-second deadline and completes when fresh
heading and position feedback confirm the turn and the hold. The planner then
finishes the remaining steps and resumes the current waypoint or leg. Timeout
or failure ends the run through the normal safe Hold handoff. Failure reasons
include `mission_command_timeout`, `mission_command_heading_unavailable` and
`mission_command_position_out_of_bounds`. Cancel uses the same confirmed Hold
path as Cancel during route navigation.

A run report may include `rule_event` while a wait or command is active. It
contains `rule_id`, `action_index` (starting at 1 within the rule), `type`
(`"wait"` or `"command"`), and whole seconds left in `remaining_s`. A command
event also includes `command_id`. Turn to heading reports its resolved
`heading_deg` in the active event. Each notification is logged by DCLink.
`last_notification` retains the latest notification for this run and includes
`rule_id`, `action_index`, `type: "notify"` and `text`.

### Observation results

Observation actions are available at waypoints and on legs. Capture holds the
current position until the JPEG is saved or its eight-second deadline expires.
Loiter here starts counting once fresh position is within 5 m horizontally and 2 m
vertically of its captured position. It has up to ten additional seconds to
acquire and maintain that position. Mark sighting waits up to three seconds for
its local record to be saved. A failed observation output or timeout ends the
run through the existing Hold handoff. Cancel and pilot takeover stop pending
work and leave completed artifacts available.

The active `run.rule_event` uses the action type, `rule_id`, `action_index`, and
`remaining_s`. Observe also includes its saved `duration_s`. History can add
an `observations` array of the latest eight completed observation actions in
chronological order. Each entry has the action type, `rule_id`, `action_index`,
`elapsed_s`, and `latitude_deg`, `longitude_deg`, `altitude_m` above HOME. The
location is the aircraft position at step start. An Observe entry carries
`duration_s`. A capture entry carries `image_name`. A Mark sighting entry carries
`sighting_name` and may carry `class_label`. `run.last_sighting` carries that
same sighting record for the map marker. The history and marker belong to the
current or latest run. The JSON and JPEG files are retained onboard in a
directory named for the run ID.

## Geographic behavior areas

Draw the boundary on the QGC Plan map. Give it a name, optionally enter an
advisory, then select it under the rule's area condition. A named area can be
reused by several rules. Keep its ID when editing its name, advisory or
vertices. If an area is removed, repair the affected rules before saving.

| Area field | Contract |
| --- | --- |
| `id` | Lowercase UUIDv4, unique among areas in the mission. |
| `name` | Pilot-facing label of 1–80 Unicode scalar values, with the same constraints as the mission name. |
| `vertices` | 3–32 `{latitude_deg, longitude_deg}` corners in boundary order. The closing edge is implicit. |
| `advisory` | Optional message of 1–100 Unicode scalar values, with the same constraints as a Notify step. |

Each vertex uses finite WGS84 degrees, with latitude strictly between -90 and
90 and longitude between -180 and 180 inclusive. Rings require distinct
vertices, nonzero area and a longitude span under 180 degrees. Intersecting or
touching nonadjacent edges and adjacent edges that double back are invalid.
Consecutive corners that continue along the same straight edge are valid.
Clockwise and counterclockwise vertex orders have the same meaning.

Membership uses fresh aircraft latitude and longitude and includes the
boundary. Longitude 180° and -180° refer to the same meridian for membership.
Membership is independent of altitude. Areas can overlap and each is evaluated
independently. Advisories are for the operator, and area-scoped rules use the
same steps and command ownership as waypoint and leg rules. The route and
aircraft geofence remain separate from these areas.

While running, `run.active_areas` lists the areas containing the aircraft's
fresh position in saved order. Each item includes `area_id`, `name` and the
optional `advisory`. The field is omitted when no area is active. The run uses
area definitions and rule references from its admitted saved revision.

## Implementation acceptance

The planning handoff consists of this contract, the schema, a synthetic example,
and the [QGC editing design](https://github.com/SynclairVision/qgroundcontrol/blob/dev-0.8-qgc-missions/docs/en/qgc-dev-guide/plan/dclink_missions.md).
Later deliveries must demonstrate these outcomes using local validation and
simulation before operational evaluation:

- Create in QGC, load/edit/save in Maintenance, and refresh the saved revision
  in QGC. All library operations work without an autopilot.
- Simultaneous saves produce one committed update and one recoverable conflict;
  Reload/Save as copy preserve the pilot's choice.
- Invalid content, unsupported plan items, duplicate waypoint IDs, interrupted
  uploads, stale sessions, and failed storage do not partially replace a mission.
- Repeated create/commit requests do not create extra missions or revisions;
  reconnects never replay an uncertain mutation into a new service session.
- Reordering waypoints preserves IDs and saved values. Aircraft upload and
  current map/flight controls retain their behavior.
- Starting requires an explicit supported saved revision and execution readiness.
  Saving a newer revision leaves the active snapshot unchanged. Unsupported
  waypoint radii or backend behavior are reported before starting.
- A waypoint arrival sequence runs its steps in order and keeps the current
  waypoint target during a wait. A following leg rule starts only after the
  previous waypoint's rules complete. Cancel during a wait follows the normal
  flight handoff.
- Missing waypoint references, nonconsecutive leg endpoints, waits on legs,
  and excess wait time are rejected before saving. Both editors preserve the
  order and stable IDs of valid rules.
- In simulation, a matching detection can satisfy a waypoint or leg rule.
  Missing, stale, and mismatched detections leave navigation running normally.
  An Anywhere rule fires at most once, and a percentage rule checks only when
  the position reaches its specified progress.
- In simulation, aircraft entry and exit update active areas and advisories.
  A rule with both an area and a detection condition fires only if both match.
  Reject malformed polygons and missing area references before a save commits.
- Discover the compatible command list without an autopilot. Save and reload a
  command at a waypoint and on a leg in both editors. A syntactically valid
  command outside the catalog is rejected by the service.
- In PX4 SITL, start a saved route with Face north followed by Notify. Confirm
  that the command holds position and altitude, reports a running step, and
  resumes the same waypoint or leg after the turn. Cancel a separate run
  during the turn and verify confirmed Hold. With synthetic stale heading or
  an expired deadline, check that the failure requests Hold and later steps
  are skipped.
- For a selected run, read recent rule decisions between ordinary status polls.
  A matched rule and a skipped rule show their saved positions and reasons.
  Repeated reads return the same decisions until new checks resolve. More than
  eight decisions retain the newest entries and report the omitted count. A
  different run ID fails explicitly.
