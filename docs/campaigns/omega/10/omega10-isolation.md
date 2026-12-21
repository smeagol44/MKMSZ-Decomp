# Inventory isolation and controller capacity

A stage-wide sweep can only recover linked processes. A saved inventory
list can survive a quit outside both the active and free chains. This is
a counterexample under a synthetic callback schedule. Actual interrupt
timing on hardware and a subsequent load into Fire remain unverified.

Run `python3 tools/run_trace.py inventory_isolation "$ROM"` from the repository
root with the research dependencies. The [probe](../../../../tools/traces/inventory/trace_inventory_isolation.py)
runs stock button translation, queue production and drain, process
allocation, context switches, inventory, pause and cleanup. It starts
with 32 synthetic sleepers and a player eligible for inventory. It models
the raw pad buffer, callback ordering, sound, Controller Pak status,
display and SI dependencies. No stage boot, real-time thread scheduling
or user save is involved.

## The ordering that matters

The [display event or timer thread](../../../../src/n64/resident/render/display_setup.c) invokes
[80015950](../../../../src/n64/resident/runtime/retrace_input.c) separately from the main loop.
[800019F0](../../../../src/n64/resident/platform/segment_wp_800019f0.c) at 800142C4 publishes mapped
buttons. The callback applies the button table, updates the pad word at
800BF2EE and can queue edges. The main loop drains the queue at
800130F8–800131A4 and then dispatches. The probe supplies the two ticks
required by the poll at 80014280. It varies one additional callback.

1. Resume [pause](../../../../src/n64/resident/runtime/pause_menu.c) by pressing Start. Input mode
   returns to 2 and scheduler mode becomes 1. Hold Start and add Z.
   Let the callback observe that combination after the drain. Index
   40 (Z pressed) awaits the next pass. Publish Z alone at 800142C4.
2. **Before the drain**, a callback adds index 11 (Start released).
   The drain walks backward, inserting at the head. The
   [inventory gate](../../../../src/n64/resident/runtime/segment_wp_80014fc0.c) runs first, sees
   Start up and launches inventory. At 80073688 the release handler
   is a saved successor. Input mode 0x16 suppresses further events.
   Another Start press cannot pause. A new Z press rejoins the saved
   list and the release handler runs. All 32 sleepers are linked.
3. **After the drain but before the gate**, the same callback clears
   Start and queues index 11 for the next pass. Inventory isolates
   only the prior list. The next drain inserts the
   [release handler](../../../../src/n64/resident/runtime/segment_8001.c) before inventory.
   Scheduler mode is still 1, so 80015428 restores input mode 2 and
   scheduler mode 0. Pressing Start while holding Z launches pause.
   Inventory does not see a new Z edge on this pass.
4. Release both, wait out the pause delay and enter Z, down, A, up, A.
   The quit at 800166CC removes inventory, resets the actor list,
   requests 800144E8 and exits. On entry to 800144E8 one controller is
   active and 32 are free. The other 32 are still behind
   [saved_next](../../../../src/n64/resident/mixed/controller.c). The count remains 33.

The narrow interval in step 3 is the remaining timing question. To
justify the Fire geometry launches from a full-pool argument, exclude
that interval or establish a sufficient lower bound **after** a quit
on every relevant route. A valid list at the next stage dispatch alone
cannot establish how many records it contains. The Water selector-six
argument has a different lower bound because a new selector progression
after reset must first have obtained its own movement processes.
