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

## Authorization

`log app` and `log jobs` read tables over the data preview of ADT, which needs `S_TABU_DIS` or `S_TABU_NAM` for
them. Logs can hold personal and business data: treat exports accordingly.
