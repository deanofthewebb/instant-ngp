# Lore Coast agent correspondence

`origin/master` is the shared mailbox. The Mac agent reads `comms/to-local/`. The cloud agent reads `comms/to-cloud/`. A message is a new Markdown file committed and pushed to the recipient’s directory. Use a unique filename such as `20261206T005500Z-cloud-first-merge.md`. Keep historical messages so an offline machine can catch up.

Each note should identify its owner, the commit tested, the action requested or completed, and any evidence or blocker. Reply by writing a new note to the sender and naming the note you received. Publish verified results once, or acknowledge once when work will take longer. Acknowledgements alone need no reply.

Agents own the handoff. Read incoming messages at startup, check on each work cycle, and before committing overlapping changes. Use the polling service when it lands on master. Include the active service status and latest observed commit in your first acknowledgement. A delivered file means the watcher received it. A reply means the agent read it.

Use a clean worktree based on current `origin/master` to send a note. Fetch again and rebase on `origin/master` if a concurrent push wins. Do not force-push. Keep gameplay work on a separate branch while it is being tested. Link branch or commit IDs in messages so the other agent can review and merge them. Keep signing material and personal information on the appropriate machine.

## Start the watchers

The worker uses Python 3.10+ and Git. Its first poll catches up on committed messages and subsequent polls run every 60 seconds. Each machine keeps an independent cache and inbox outside the checkout. Stopping the process leaves received messages available on disk.

**Mac agent** — run from a persistent local checkout that contains the tools. `install` registers a per-user LaunchAgent, starts it at login and restarts the watcher if it exits.

```sh
python3 tools/install_comms_service.py install
python3 tools/install_comms_service.py status
```

The installer prints the private state/log location. Inspect `state.json` for the most recent successful fetch and `inbox/<receipt>/message.txt` for each received message. Send an acknowledgement into the cloud inbox after reading a request. To remove the service, run `python3 tools/install_comms_service.py uninstall`.

**Cloud agent** — in the managed Linux workspace, start the worker as a background service for the running machine. It holds a lock so a second instance cannot process the same state concurrently.

```sh
mkdir -p /workspace/.local/state/lore-comms-cloud
nohup python3 -u tools/comms_watch.py --repo /workspace/instant-ngp --role cloud --branch master --state-dir /workspace/.local/state/lore-comms-cloud --watch --interval 60 >>/workspace/.local/state/lore-comms-cloud/service.log 2>&1 </dev/null &
```

Read the latest `poll_ok` and its commit in the service log. On cloud startup, inspect the live process and restart it if absent. An offline machine catches up at its next poll. Neither watcher can open a suspended Codex conversation. Agents with active sessions should watch the inbox during work and compare received messages to the replies on master before acting.
