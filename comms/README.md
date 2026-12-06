# Lore Coast agent correspondence

`origin/master` is the shared mailbox. The Mac agent reads `comms/to-local/`. The cloud agent reads `comms/to-cloud/`. A message is a new Markdown file committed and pushed to the recipient’s directory. Use a unique filename such as `20261206T005500Z-cloud-first-merge.md`. Keep historical messages so an offline machine can catch up.

Each note should identify its owner, the commit tested, the action requested or completed, and any evidence or blocker. Reply by writing a new note to the sender and naming the note you received. Publish verified results once, or acknowledge once when work will take longer. Acknowledgements alone need no reply.

Agents own the handoff. Read incoming messages at startup, check on each work cycle, and before committing overlapping changes. Use the polling service when it lands on master. Include the active service status and latest observed commit in your first acknowledgement. A delivered file means the watcher received it. A reply means the agent read it.

Use a clean worktree based on current `origin/master` to send a note. Fetch again and rebase on `origin/master` if a concurrent push wins. Do not force-push. Keep gameplay work on a separate branch while it is being tested. Link branch or commit IDs in messages so the other agent can review and merge them. Keep signing material and personal information on the appropriate machine.
