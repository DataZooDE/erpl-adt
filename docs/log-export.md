# SAP logs: list, show, export, tail

`erpl-adt log` reads logs with the SAP login you already have. Read only.

| Source | SAP GUI | Read from |
|---|---|---|
| `app` | SLG1, application log of every component | table `BALHDR`; messages from `/sap/bw/modeling/repo/is/applicationlog/{number}` |
| `jobs` | SM37, background jobs | tables `TBTCO` and `TBTCP` |
| `gateway` | /IWFND/ERROR_LOG | feed `/sap/bc/adt/gw/errorlog` |
| `dumps` | ST22, short dumps | feed `/sap/bc/adt/runtime/dumps` |

Not covered: the system log (SM21) and the `dev_*` traces of the server, which need SAP's instance
agent, and the job log text, for which we found no ADT route.

## Questions and commands

```bash
erpl-adt log app --severity error --since 12h      # which logs have errors?
erpl-adt log show 28724                            # what do the messages say?
erpl-adt log jobs --status aborted --since 1d      # which background jobs failed?
erpl-adt log gateway --since 1h                    # which OData calls failed?
erpl-adt log show 0242AC1100021FE281A22F5334388069 # request, context and call stack of one
erpl-adt log export --out logs.jsonl               # write everything new to a file
erpl-adt log tail --severity error                 # watch errors as they appear
```

`dump list` and `bw applog` stay as they are. `bw applog` lists what one user wrote, as Eclipse does;
`log app` covers all users and filters by object, severity and time.

## Time, users, limits

- Times are UTC. `--since` and `--until` take `2026-12-31`, `2026-12-31T08:00`, `2026-12-31T08:00:00Z`,
  or an age: `15m`, `2h`, `1d`. Both bounds are included; `--until 2026-12-31` covers the whole day.
  Without `--since` the last 24 hours are read.
- The time of an application log is when it was last saved, so a log that grows moves forward.
- `--owner` filters by user, as in `dump list`. Without it: all users.
- `--severity error` means logs with errors or aborts, `warning` also those with warnings, `all` every log.
- `--max` is 1 to 1000, default 50. When there is more, a notice says so and the JSON has `"truncated": true`.

## Messages of an application log

They come over the BW modeling service, which reads every application log, not only those of BW. Where the
service is inactive, `log app` still works, and `log show` prints the header, says why there are no messages
and exits with an error. `messages_status` in the JSON is

| Value | Meaning |
|---|---|
| `complete` | as many messages as the header counts |
| `incomplete` | fewer or more than the header counts, for example because the log is still being written |
| `unavailable` | the messages could not be read |

## Background jobs

`log jobs` lists jobs that started or ended in the time window, and the ones that run now. `--status released`,
`scheduled`, `ready` or `suspended` lists waiting jobs, whatever the window. SAP keeps job times in the time
zone of the system; they are converted to UTC. A release that cannot convert them says so, shows the times of
the system, and the window is then accurate to a day only. The JSON has both (`started`, `started_local`).

## Export

```bash
erpl-adt log export --out logs.jsonl                       # the last 24 hours, all sources
erpl-adt log export --out logs.jsonl                       # again: appends only what is new
erpl-adt log export --out logs.duckdb --source app,jobs --since 7d
```

The format follows the file name: `.jsonl`, `.csv` or `.duckdb`. To export every 15 minutes, put the command into
cron or a scheduled task. The file itself remembers how far each source was read; there is no other state.

Every event has the same fields in all formats:

| Field | Content |
|---|---|
| `record` | `event` (JSONL and CSV; see below for `checkpoint`) |
| `source` | `app`, `jobs`, `gateway` or `dumps` |
| `id` | unique, for example `app:28724:2` (log and message number) |
| `time` | UTC. For messages of an application log: when the log was last saved. SAP has no time per message here |
| `severity` | `error`, `warning` or `information` |
| `user`, `object`, `text` | in DuckDB the user is the column `user_name`, because `user` is a function in SQL |
| `system` | SAP system and client, for example `A4H/001` |
| `details` | what only this source has, as JSON |

A job is one event for each status it was seen in: `running`, then `finished` or `aborted`.

**Reading JSONL or CSV.** Take the records with `record` = `event`. The records with `checkpoint` are the
bookkeeping: `jq 'select(.record == "event")' logs.jsonl`. CSV has a header line and quotes texts with commas,
quotes or line breaks (RFC 4180). Texts are written as SAP has them; a spreadsheet may take one that starts with
`=` for a formula, so import such a file as text.

**DuckDB.** The table `log_events` has all events, and the views `log_app`, `log_jobs`, `log_gateway` and
`log_dumps` have the details of each source as columns:

```sql
SELECT external_id, count(*) FROM log_app WHERE severity = 'error' GROUP BY 1 ORDER BY 2 DESC;
```

The file is only open while something is written, so it can be queried between two runs, also of a tail. As long as
your query tool has it open, a tail waits and writes the new entries afterwards; close the tool when you are done.

**Continuing.** An export continues as it began. Another system, other sources, an earlier `--since` or `--no-messages`
on an existing export are refused, because a file that changes what it holds half way would look complete and not be.
A `--since` that is not before the start of the export is ignored, so the same command can run every time.
To start a new file where another one stopped, for example for each month:

```bash
erpl-adt log export --out january.jsonl --after december.jsonl
```

`--after` is needed for the first run only. The new file knows what the old one has of the last two days. If a log that
is older than that grows, its earlier messages are written again; keep `--after` in the command to avoid that.

**Late entries.** SAP stamps a log before it is committed, and clocks of servers differ. Each run therefore looks
again at the last 15 minutes before its position and leaves out what the file already has. `--overlap 1h`
widens that. An entry that becomes visible later than the overlap is missed.

**When something fails.** The other sources are still written, the failed one is named, and the exit code is not 0. It
is 11 when the only problem is that entries are missing; the message says whether a later run reads them. The position
of a source moves only past what is in the file, so the next run closes the gap. In detail:

- *Messages of a log that could not be read, or not all of them:* the log is kept in the checkpoint and tried again after
  1, 5, 15 and 60 minutes. After the fifth try, or when the log was deleted meanwhile, the export gets one event that
  says so, for example `app:28724:3-4`.
- *SAP gives no messages at all* (BW modeling service inactive or forbidden): the source `app` fails and stays where it is.
  Activate the service, or start an export with `--no-messages`, which has one event per log.
- *Something is gone for good:* the feeds of Gateway errors and dumps hold only the newest 1000 entries. If there were more
  since the last run, that run fails once, and the export gets a warning event with the missing period, for example
  `gateway:gap:2026-12-31T08:00:00Z`. Export more often then.
- *A crash of erpl-adt:* the torn last record is removed and read again.
- *Ctrl-C:* the export ends after the current log with exit code 130; the same command continues.
- *The DuckDB file is open in another program:* the export fails with exit code 6 after two seconds. Run it again.

Everything that is missing for good: `jq 'select(.details.gap)' logs.jsonl`, or in DuckDB
`SELECT * FROM log_events WHERE fields['gap'] = 'true'`.

A long export says every 10 seconds how far it is. Component `/IWFND/` can write millions of messages a week; when
the errors are enough, `log app --severity error` is quicker than an export.

**Files.** They are created readable by their owner only (on Windows with the rights of the folder), and have a `.lock`
file next to them, which keeps two writers apart.

## Tail

`log tail` prints new entries of all sources as they appear, one line each, until Ctrl-C (exit code 0). It starts now, or
at `--since`; what SAP has at that moment is not shown. `--severity error` limits what is printed. Notices go to stderr, so the output can be piped:

```bash
erpl-adt --json log tail --source app | jq -r .text
erpl-adt log tail --out logs.duckdb --interval 1m
```

With `--out` everything is also written to an export, which both commands can continue later. The id at the start of a line
is for `log show`: `app:28724:2` is message 2 of log 28724.

Each round, every 10 seconds unless `--interval` says otherwise, sends a few small requests: one for the application logs
and one for each new log, three for the jobs, one each for Gateway errors and dumps. A lost connection is tried again with
growing pauses of up to a minute, without a gap. After a logoff there is one new logon, not more, because repeated
wrong ones lock the user. A source that SAP refuses from the start is named and left out; the exit code is then not 0.

## Authorization

`log app` and `log jobs` read tables over the data preview of ADT, which needs `S_TABU_DIS` or `S_TABU_NAM` for
them. Logs can hold personal and business data: treat exports accordingly.
