### Changed

- In builds with `ZORBA_FOR_ONE_THREAD_ONLY=OFF`, copying and releasing a
  reference to a node takes no lock: it is one atomic operation on the node,
  and the node's tree is written only when the node gains its first reference
  or loses its last one, on a per-thread counter once several threads use the
  tree. Queries that navigate one shared document now run faster on more
  threads instead of slower (XMark q08 on 4 threads: 3.3 times the throughput
  of 1 thread, was 0.3).
