# Project Documentation

## Phase 1: Object Storage
📸 1A — Test Objects Output

![Output 1](Images/Picture1.png)

All test cases passed successfully. This confirms:
- Object writing and reading works correctly
- Deduplication using hashing is achieved
- Integrity checks ensure data is not corrupted

📸 1B — Object Storage Structure

![Output 2](Images/Picture2.png)

The object store uses directory sharding based on the first two characters of the hash. This avoids large directories and improves filesystem performance.

## Phase 2: Tree Objects
📸 2A — Tree Test Output

![Output 3](Images/Picture3.png)

Tree tests passed successfully, verifying:
- Correct serialization and parsing
- Deterministic ordering of entries

📸 2B — Raw Tree Object

![Output 4](Images/Picture4.png)

The raw output shows:
- File modes (100644, 040000, etc.)
- Object hashes
- File names
This demonstrates how directory structures are stored internally.

## Phase 3: Index (Staging Area)
📸 3A — Init, Add, Status

![Output 5](Images/Picture5.png)

The status command correctly displays staged files, confirming the index is working.

📸 3B — Index File

![Output 6](Images/Picture6.png)

The index file is stored in a readable format containing:
- Mode
- Hash
- Modification time
- File size
- File path

## Phase 4: Commits and History
📸 4A — Commit Log

![Output 7](Images/Picture7.png)

The log shows commit history including:
- Commit hash
- Author
- Timestamp
- Commit message
This confirms commit chaining works correctly.

📸 4B — Object Growth

![Output 8](Images/Picture8.png)

The number of stored objects increases with each commit, showing:
- Blob objects
- Tree objects
- Commit objects

📸 4C — HEAD and Branch Reference

![Output 9](Images/Picture9.png)

- HEAD points to the current branch
- Branch file stores the latest commit hash

Final Integration Test

![Output 10](Images/Picture10.png)
![Output 11](Images/Picture11.png)

All tests passed successfully, confirming the system works end-to-end.

## Analysis Questions
Q5.1 — Checkout Implementation

To implement pes checkout <branch>:
- Read .pes/HEAD and update it to point to the new branch
- Read the commit hash from .pes/refs/heads/<branch>
- Load the corresponding tree object
- Replace files in the working directory to match the tree

This operation is complex because:
- Existing files must be overwritten safely
- There can be conflicts with modified files
- Directory structures must be recreated accurately
  
Q5.2 — Detect Dirty Working Directory

To detect conflicts:
- Compare working directory files with index entries
- Check file metadata (mtime, size)
- If differences exist → file is modified

If a file:
- differs from index AND
- differs from target branch
Then checkout must be blocked to prevent data loss.

Q5.3 — Detached HEAD

Detached HEAD occurs when:
- HEAD directly points to a commit instead of a branch
In this state:
- New commits are created but not attached to any branch
- These commits can be lost if no reference points to them
Recovery:
- Use the commit hash
- Create a new branch from that commit
  
Q6.1 — Garbage Collection

Algorithm:
- Start from all branch references
- Traverse commits → trees → blobs
- Mark all reachable objects
- Delete unreferenced objects
Efficient tracking:
- Use a hash set to store visited objects
For large repositories:
- All reachable objects must be visited once
  
Q6.2 — GC Race Condition

Problem:
- Garbage collection may delete objects while a commit is being created

Race condition:
- Commit creates a new object
- GC runs before HEAD is updated
- Object appears unreferenced and gets deleted

Solution:
- Use locking mechanisms
- Ensure GC does not run during write operations





