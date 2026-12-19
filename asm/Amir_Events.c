/*
 * Amir video intercom | Which event wins this scan?
 *
 * Host teaching model. No hardware writes, credentials, network or timers run here.
 * Build: cc -std=c11 -Wall -Wextra -Werror Amir_Events.c -o amir_events
 * Run:   ./amir_events             show worked examples and run checks
 *        ./amir_events BELL        list all receivers for one name
 *        ./amir_events --list      list all names
 *
 * Start with demo(), then decide(), then select_C() and ev_BELL().
 * Each call receives a fresh snapshot. Adapters must validate identity, generation,
 * time, sensor health and permissions before populating it. An event predicate
 * can be true even if the current state does not listen to that event.
 * Results are proposed transitions only. The application owns state storage,
 * atomic actions, hardware interlocks, epoch changes and deadline management.
 * Keep physical protection and egress independent. Never wire this demo to a lock.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

enum region { S, P, D, L, A, R, C, V, B, N, U, F, M, COUNT };
enum state {
    S_BOOT, S_TEST, S_NORMAL, S_LIMITED, S_BLOCKED, S_MAINT,
    P_SENSE, P_LINE, P_BATTERY, P_LOW, P_CRITICAL,
    D_UNKNOWN, D_CLOSED, D_PASSAGE, D_UNEXPLAINED, D_HELD,
    L_INHIBIT, L_OFF_CHECK, L_WAIT_SECURE, L_READY, L_PICKUP, L_RELEASED,
    A_IDLE, A_VERIFY, A_SECOND, A_POLICY, A_OFFER, A_DENIED,
    R_OFF, R_PROBE, R_READY, R_CAPTURE, R_BACKOFF, R_ISOLATED,
    C_IDLE, C_VIEW, C_RINGING, C_LOCAL, C_PHONE, C_ENDING,
    V_OFF, V_START, V_STREAM, V_STOP, V_RETRY, V_FAILED,
    B_MUTED, B_START, B_TALK, B_RECOVER, B_DRAIN, B_FAILED,
    N_DOWN, N_CONNECT, N_UP, N_BACKOFF,
    U_SLEEP, U_HOME, U_LIVE, U_STATUS, U_FAILED,
    F_CLEAR, F_ACTIVE, F_ACKED, F_LATCHED,
    M_IDLE, M_MENU, M_DRAFT, M_COMMIT, M_STAGE, M_FINISH,
    STATE_END
};
struct scan {
    /* Current states. s_next is recomputed inside decide(). */
    enum state s, p, d, l, a, r, c, v, b, n, u, f, m, s_next;

    /* Monotonic ms. Arm on entry. Zero means unarmed, not "expired".
       The producer is responsible for arming required deadlines. */
    uint64_t now, retry_by[COUNT];
    uint64_t test_by, service_by, sense_by, stable_by;
    uint64_t held_by, off_by, close_by, cool_by;
    uint64_t auth_by, offer_by, pulse_by, pick_by;
    uint64_t notice_by, probe_by, capture_by, view_by;
    uint64_t ring_by, talk_by, drain_by, video_start_by;
    uint64_t frame_by, video_stop_by, audio_start_by, samples_by;
    uint64_t audio_stop_by, connect_by, panel_by, ui_by;
    uint64_t clear_by, remind_by, draft_by, write_by;
    uint64_t stage_by;
    unsigned missed_reader_beats, buffer_errors_1s, missed_beats;
    /* Shared adapter facts */
    bool contact_valid, closed_stable, open_stable;
    bool raw_open, latch_valid, latch_engaged;
    bool off_proven, power_valid, power_usable;
    bool line_good, backup_good, supply_trip;
    bool source_allowed, source_live, rate_limited;
    bool entry_mask, stop_mask, rail_ok;
    bool hard_trip, veto, video_allowed;
    bool video_power, sink_allowed, phone_video_ok;
    bool remote_trusted, audio_allowed, local_audio_ok;
    bool phone_audio_ok;
    /* Shared rules */
    bool reset_seen, reboot_requested, invalid_state;
    bool invariant_broken, dispatcher_ok, critical_queue_lost;
    bool clock_ok, binding_live, policy_epoch_ok;
    bool source_revoked, reader_enabled, reader_budget;
    /* Startup and operating mode */
    bool boot_loop, selection_done, trusted_target;
    bool fallback_valid, rejected_trial, trial_boot;
    bool core_failed, tests_complete, core_passed;
    bool admin_request, admin_verified, present_local;
    bool service_power_ok, warn_mask, repair_request;
    bool recovery_verified, strike_isolated, recovery_ready;
    bool new_service_hazard, operator_trusted, write_fence_failed;
    bool service_exit_received, cancel_service;
    /* Supply and battery */
    bool low_reserve;
    /* Door position */
    bool passage_evidence;
    /* Strike and independent feedback */
    bool drive_checks_ready, off_in_time, close_check_active;
    bool latch_in_time, cooldown_free, policy_current;
    bool unused_offer, audit_reserved, cancel_permit;
    bool permit_live, pickup_in_time, current_in_range;
    bool keeper_released, feedback_valid;
    /* Credential and release authorization */
    bool request_arrived, request_current, proof_result;
    bool proof_bound, proof_valid, second_arrived;
    bool second_request_current, policy_result, policy_bound;
    bool policy_allow, more_factors, second_matches;
    /* Modular credential readers */
    bool reader_quarantined, probe_failed, probe_complete;
    bool identity_ok, self_test_ok, reader_present;
    bool reader_io_error, reader_armed, input_active;
    bool input_was_active, sample_complete, sample_usable;
    bool reader_reset_request, repair_authorized, reader_repaired;
    bool reader_exhausted;
    /* Visitor and call handling */
    bool bell_down, bell_was_down, bell_budget_ok;
    bool preview_request, indoor_verified, preview_cancel;
    bool camera_failed, call_cancel, session_revoked;
    bool global_decline, hangup, local_answer;
    bool local_session_ok, phone_answer, invitation_live;
    bool audio_failed, streams_isolated, buffers_safe;
    /* Camera and video */
    bool video_quarantined, video_error, malformed_frame;
    bool camera_started, camera_generation_ok, read_succeeded;
    bool frame_valid, camera_stopped, no_borrow;
    bool video_fenced, camera_reset_request, camera_test_ok;
    bool retry_requested, camera_exhausted;
    /* Two-way audio */
    bool audio_quarantined, audio_route_changed, codec_error;
    bool codec_started, both_paths_ready, audio_generation_ok;
    bool codec_stopped, audio_fenced, queues_empty;
    bool codec_reset_request, audio_test_ok, codec_exhausted;
    /* Remote phone connection */
    bool network_enabled, paired, network_power;
    bool transport_error, handshake_denied, handshake_complete;
    bool peer_bound, message_arrived, message_valid;
    bool message_fresh, message_scoped;
    /* Indoor LCD and buttons */
    bool panel_fault, touch_stuck, panel_awake;
    bool alarm_needs_display, blocking_alert, wake_edge;
    bool panel_input_ok, details_edge, ui_action;
    bool ui_session_ok, back_edge, ack_edge;
    bool operator_can_ack, incident_selected, panel_reset_request;
    bool panel_test_ok, controls_released;
    /* Fault detection and memory */
    bool cause_active, restored_active, retained_latch;
    bool recovery_test_ok, ack_arrived, incident_matches;
    bool severity_rose, clear_request, clearance_saved;
    bool manual_clear;
    /* Service, configuration and updates */
    bool service_session_valid, edit_request, can_edit;
    bool update_request, can_update, inactive_ready;
    bool update_time_ok, exit_pressed, write_pending;
    bool edit_cancel, draft_invalid, draft_valid;
    bool edit_confirmed, write_error, readback_mismatch;
    bool write_durable, readback_verified, package_rejected;
    bool stage_interrupted, manifest_valid, image_verified;
    bool slot_readback_ok;
};
struct choice {
    enum state to;
    const char *id, *event;
};
struct plan { struct choice next[COUNT]; };

static bool due(uint64_t now, uint64_t by) { return by != 0 && now >= by; }
static bool before(uint64_t now, uint64_t by) { return by != 0 && now < by; }

static bool running(enum state q)
{
    return q == S_NORMAL || q == S_LIMITED;
}

static bool secure(const struct scan *x)
{
    return x->d == D_CLOSED && x->contact_valid && x->closed_stable && !x->open_stable &&
           !x->raw_open && x->latch_valid && x->latch_engaged && x->off_proven;
}

static bool backup_only(const struct scan *x)
{
    return x->power_valid && x->power_usable && !x->line_good && x->backup_good &&
           !x->supply_trip;
}

static bool admissible(const struct scan *x)
{
    return x->l == L_READY && secure(x) && x->source_allowed && x->source_live &&
           !x->rate_limited && !x->entry_mask && !x->stop_mask && x->rail_ok && !x->hard_trip &&
           !x->veto;
}

static bool view_active(const struct scan *x)
{
    return x->c == C_VIEW || x->c == C_RINGING || x->c == C_LOCAL || x->c == C_PHONE;
}

static bool video_wanted(const struct scan *x)
{
    return view_active(x) && x->video_allowed && x->video_power && x->sink_allowed && (x->c !=
           C_PHONE || (x->phone_video_ok && x->remote_trusted && x->n == N_UP));
}

static bool audio_wanted(const struct scan *x)
{
    return x->audio_allowed && ((x->c == C_LOCAL && x->local_audio_ok) || (x->c == C_PHONE &&
           x->phone_audio_ok && x->remote_trusted && x->n == N_UP));
}

/* Event producers. One observation per scan, with no side effects. */

/* Reset controller / boot entry | Edge
 * At power-on, after a watchdog or brownout reset, or on a deliberate reboot, discard all
 * volatile sessions. A dead CPU cannot dispatch this event. Initialize safe hardware first,
 * then model the new boot with RESET.
 */
static bool ev_RESET(const struct scan *x)
{
    return x->reset_seen || x->reboot_requested;
}

/* Runtime integrity monitor | Level
 * A state value is illegal, an invariant fails, essential work is lost or execution timing
 * becomes untrustworthy. Stop relying on the scheduler. The example reports the reset
 * decision. An independent supervisor must enforce it.
 */
static bool ev_KERNEL_BAD(const struct scan *x)
{
    return x->invalid_state || x->invariant_broken || !x->dispatcher_ok || x->critical_queue_lost
           || !x->clock_ok;
}

/* Supervisor mode check | Level
 * Either the present or selected next mode is outside NORMAL and LIMITED. Cancel visitor,
 * authorization, reader, network and media work on this scan. The condition stays true through
 * startup or service.
 */
static bool ev_RUN_LOST(const struct scan *x)
{
    return !running(x->s) || !running(x->s_next);
}

/* Strike interlock | Level
 * A current or retained blocker, unsafe supply, independent trip input or departure from RUN
 * overrides the lock machine. Drop the command even in PICKUP. Keep monitoring actual current
 * after the cut.
 */
static bool ev_TRIP(const struct scan *x)
{
    return ev_RUN_LOST(x) || x->stop_mask || x->entry_mask || !x->rail_ok || x->hard_trip;
}

/* Authorization supervisor | Level
 * A request in VERIFY, SECOND or POLICY lost its original session, reader, privileges or
 * policy version. Erase its proof. In OFFER the equivalent check causes REFUSE. A later
 * reconnect must not restore the request.
 */
static bool ev_CONTEXT_LOST(const struct scan *x)
{
    return !x->binding_live || !x->source_live || !x->policy_epoch_ok || x->entry_mask ||
           x->source_revoked;
}

/* Service supervisor | Level
 * The supervisor is outside maintenance or leaving it now. End the service transaction, fence
 * writes and drop drafts. A newly granted maintenance session starts on the following scan.
 */
static bool ev_SERVICE_CLOSED(const struct scan *x)
{
    return x->s != S_MAINT || x->s_next != S_MAINT;
}

/* Reader configuration manager | Level
 * The approved hardware configuration excludes this adapter or its power allocation was
 * withdrawn. Discard its input. A configured reader that disappears unexpectedly instead
 * produces READER_BAD.
 */
static bool ev_DISABLE(const struct scan *x)
{
    return !x->reader_enabled || !x->reader_budget;
}

/* Trusted loader | Level
 * After inspecting slots and boot records, no permitted image remains, or the failed-boot
 * limit was reached. Enter restricted recovery. While verification is pending, leave
 * selection_done false.
 */
static bool ev_BOOT_FAIL(const struct scan *x)
{
    return x->boot_loop || (x->selection_done && !x->trusted_target && !x->fallback_valid);
}

/* Trusted loader | Result
 * Before launching a trial image, the loader rejects it or sees an unconfirmed earlier
 * attempt. A verified fallback exists. Select it once, update the boot record and restart
 * selection. Clear the rejected-trial result after handling.
 */
static bool ev_TRIAL_BAD(const struct scan *x)
{
    return x->selection_done && x->rejected_trial && x->fallback_valid;
}

/* Trusted loader | Result
 * The selected image and boot metadata pass verification. Begin the mandatory checks. This
 * establishes permission to execute the image, not permission to operate the strike.
 */
static bool ev_IMAGE_OK(const struct scan *x)
{
    return x->selection_done && x->trusted_target && !x->rejected_trial && !x->boot_loop;
}

/* Trial boot monitor | Deadline / result
 * An unconfirmed candidate fails a mandatory test or fails to finish before the trial
 * deadline. Record the failed attempt and return to the loader. This row precedes ordinary
 * TEST_FAIL.
 */
static bool ev_TRIAL_FAIL(const struct scan *x)
{
    return x->trial_boot && (x->core_failed || due(x->now, x->test_by));
}

/* Power-on self-test | Deadline / result
 * A mandatory RAM, configuration, supply or control-I/O test fails, or the self-test deadline
 * arrives. A missing optional camera is normally a warning instead. During a trial the earlier
 * TRIAL_FAIL row wins.
 */
static bool ev_TEST_FAIL(const struct scan *x)
{
    return x->core_failed || due(x->now, x->test_by);
}

/* Power-on self-test | Result
 * All mandatory checks finished before timeout, including restoration of retained fault masks.
 * A remaining STOP sends the system to BLOCKED. An entry restriction or optional warning gives
 * LIMITED. Otherwise select NORMAL.
 */
static bool ev_TEST_DONE(const struct scan *x)
{
    return x->tests_complete && x->core_passed && !x->core_failed && before(x->now, x->test_by);
}

/* Fault aggregator | Level
 * Any unresolved system-wide blocker is present while running. For example, a critical supply
 * failure can end all sessions in the same scan. Include newly sampled as well as remembered
 * causes in this flag.
 */
static bool ev_STOP_SET(const struct scan *x)
{
    return x->stop_mask;
}

/* Authenticated indoor service UI | Edge
 * The local operator requests maintenance and passes role, physical presence, power and idle
 * checks. The door must be proven secure. A competing STOP has higher priority.
 */
static bool ev_ADMIN_ENTER(const struct scan *x)
{
    return x->admin_request && x->admin_verified && x->present_local && x->service_power_ok &&
           x->c == C_IDLE && x->a == A_IDLE && secure(x);
}

/* Capability manager | Level
 * At least one feature is impaired or application entry is inhibited. NORMAL becomes LIMITED.
 * A failed camera can leave an audio call working. A simultaneous STOP overrides this row.
 */
static bool ev_WARN_SET(const struct scan *x)
{
    return x->warn_mask || x->entry_mask;
}

/* Capability manager | Level
 * All restrictions have cleared after the required tests or stable dwell. Restore available
 * capabilities. Never resume an old call, authorization or unlock command automatically.
 */
static bool ev_WARN_CLEAR(const struct scan *x)
{
    return !x->warn_mask && !x->entry_mask && !x->stop_mask;
}

/* Trusted recovery console | Edge
 * A physically present authorized technician requests restricted repair from BLOCKED. This
 * example requires physical strike isolation before recovery work and a trusted recovery
 * environment.
 */
static bool ev_REPAIR_ENTER(const struct scan *x)
{
    return x->repair_request && x->recovery_verified && x->present_local && x->service_power_ok
           && x->strike_isolated;
}

/* Recovery supervisor | Level
 * The last system blocker has cleared and recovery checks permit another boot. Run the
 * verified startup path again. A stored manual fault must be cleared separately. Simply
 * pressing ACK cannot satisfy this condition.
 */
static bool ev_RETEST(const struct scan *x)
{
    return !x->stop_mask && x->recovery_ready;
}

/* Maintenance supervisor | Level
 * A new unsafe condition, lost operator trust or a write that cannot be isolated interrupts
 * service. Abort takes priority over normal exit. Preserve the last known valid record and
 * investigate before continuing.
 */
static bool ev_SERVICE_ABORT(const struct scan *x)
{
    return x->new_service_hazard || !x->operator_trusted || x->write_fence_failed;
}

/* Maintenance coordinator | Level
 * The supervisor received the FINISH request, the operator cancelled or service timed out.
 * Return through verified boot. A request to exit does not prove that a staged update
 * succeeded.
 */
static bool ev_SERVICE_EXIT(const struct scan *x)
{
    return x->service_exit_received || x->cancel_service || due(x->now, x->service_by);
}

/* Power monitor | Level
 * A hardware trip, unusable supply or invalid critical measurement makes operation unsafe.
 * Initial sensing gets a bounded qualification interval with the strike inhibited. Once
 * qualified, losing a critical reading trips immediately.
 */
static bool ev_P_CRIT(const struct scan *x)
{
    return x->supply_trip || (x->power_valid && !x->power_usable) || (!x->power_valid && (x->p !=
           P_SENSE || due(x->now, x->sense_by)));
}

/* Power classifier | Level
 * Mains is unavailable and qualified backup power is usable but below the low-reserve
 * threshold. Shed video and network demand. Check the rail separately before allowing any
 * strike command.
 */
static bool ev_P_LOW(const struct scan *x)
{
    return backup_only(x) && x->low_reserve;
}

/* Power classifier | Level
 * The mains source is unavailable but the qualified battery can support normal backup
 * operation. Use a load-qualified measurement with hysteresis so small voltage changes do not
 * toggle states.
 */
static bool ev_P_BAT(const struct scan *x)
{
    return backup_only(x) && !x->low_reserve;
}

/* Power classifier | Level
 * Mains and required rails are stable within the board limits. If mains returns while the
 * machine is in CRITICAL, first satisfy P_STABLE and requalify in SENSE.
 */
static bool ev_P_LINE(const struct scan *x)
{
    return x->power_valid && x->power_usable && x->line_good && !x->supply_trip;
}

/* Power recovery timer | Deadline
 * The supply remained continuously healthy for the recovery dwell, nominally 5 s. On any new
 * bad reading cancel the dwell and start again only after health returns. SENSE reclassifies
 * the source.
 */
static bool ev_P_STABLE(const struct scan *x)
{
    return x->power_valid && x->power_usable && !x->supply_trip && due(x->now, x->stable_by);
}

/* Supervised door contact | Level
 * The door leaf, meaning the swinging panel, has stayed closed for the debounce interval. A
 * typical example is 30 ms. This starts latch verification. The door may still be physically
 * unsecured.
 */
static bool ev_LEAF_CLOSED(const struct scan *x)
{
    return x->contact_valid && x->closed_stable && !x->raw_open;
}

/* Supervised door contact | Level
 * An open signal survives debounce. From CLOSED, use the one-time evidence captured on the raw
 * opening to classify a permitted passage. Unknown history or missing evidence means an
 * unexplained opening. The raw edge can cut drive earlier.
 */
static bool ev_LEAF_OPEN(const struct scan *x)
{
    return x->contact_valid && x->open_stable;
}

/* Input supervision | Level
 * The contact wiring is open, shorted, contradictory or stale. Mark position unknown and
 * inhibit release through E07. During normal debounce both stable flags can briefly be false
 * without a circuit fault.
 */
static bool ev_CONTACT_BAD(const struct scan *x)
{
    return !x->contact_valid || (x->closed_stable && x->open_stable);
}

/* Open-door timer | Deadline
 * The leaf remains open at the original held-open deadline, nominally 30 s after qualified
 * opening. Do not restart this timer for repeated samples. A qualifying closure has higher
 * priority.
 */
static bool ev_HELD_DUE(const struct scan *x)
{
    return x->contact_valid && x->open_stable && due(x->now, x->held_by);
}

/* Release interlock | Level
 * The controller is in RUN, supply and protection checks are ready and all relevant trips have
 * cleared. This only begins OFF verification. It never turns the strike on.
 */
static bool ev_DRIVE_SAFE(const struct scan *x)
{
    return !ev_TRIP(x) && x->drive_checks_ready;
}

/* Current monitor | Deadline
 * The off-current deadline arrives without prior timely proof that current fell. A late sample
 * must not erase a missed deadline. Keep this monitor running even if another rule has already
 * forced INHIBIT. Raise E10.
 */
static bool ev_OFF_DUE(const struct scan *x)
{
    return due(x->now, x->off_by) && !x->off_in_time;
}

/* Current monitor | Level
 * Measured current fell into the OFF range before the allowed decay deadline and remains
 * valid. Capture the timely proof with the falling-edge generation. A GPIO reading alone
 * cannot establish this.
 */
static bool ev_OFF_OK(const struct scan *x)
{
    return x->off_in_time && x->off_proven;
}

/* Latch monitor | Deadline
 * The leaf is qualified closed, release has ended, and latch engagement was not confirmed
 * within the close allowance. Report E12 even if a late sample subsequently looks good. An
 * open leaf uses the held-open timer instead.
 */
static bool ev_SECURE_DUE(const struct scan *x)
{
    return x->close_check_active && due(x->now, x->close_by) && !x->latch_in_time;
}

/* Door and driver supervisor | Level
 * Closed contact, valid engaged latch and measured OFF agree. The cooldown has elapsed or no
 * earlier pulse requires it. READY permits a new decision only. It does not grant entry.
 */
static bool ev_SECURE_OK(const struct scan *x)
{
    return secure(x) && x->latch_in_time && (x->cooldown_free || due(x->now, x->cool_by));
}

/* Door and driver supervisor | Level
 * While READY, a raw opening, lost latch indication, stale feedback or absent OFF proof
 * immediately withdraws readiness. The filtered contact event may come later. A trip overrides
 * this local route.
 */
static bool ev_SECURE_LOST(const struct scan *x)
{
    return !secure(x);
}

/* Joint authorization and strike arbiter | Decision
 * On the first scan with an offer, recheck every permission and physical input. Both A14 and
 * L07 must be selected together. The real controller would spend the offer before a bounded
 * command. No driver, button or network packet may post this decision directly.
 */
static bool ev_PULSE_START(const struct scan *x)
{
    return running(x->s) && running(x->s_next) && x->a == A_OFFER && x->l == L_READY && secure(x)
           && !x->stop_mask && !x->entry_mask && x->rail_ok && before(x->now, x->auth_by) &&
           before(x->now, x->offer_by) && x->source_live && x->binding_live && !x->source_revoked
           && x->policy_epoch_ok && x->policy_current && x->unused_offer && x->audit_reserved &&
           !x->veto && !x->hard_trip && !x->cancel_permit;
}

/* Pulse supervisor | Edge / deadline
 * During PICKUP or RELEASED, stop drive on a raw opening, cancellation, revoked permit or
 * original pulse deadline. Capture valid passage evidence at the raw edge. A later command
 * must never extend the deadline.
 */
static bool ev_CUT(const struct scan *x)
{
    return x->raw_open || x->cancel_permit || !x->permit_live || due(x->now, x->pulse_by);
}

/* Strike pickup timer | Deadline
 * The requested current and mechanical release were not both confirmed before the pickup
 * limit, nominally 250 ms after PULSE_START. Stop drive and raise E11. Do not retry
 * automatically.
 */
static bool ev_PICK_DUE(const struct scan *x)
{
    return due(x->now, x->pick_by) && !x->pickup_in_time;
}

/* Current and keeper monitors | Level
 * Current and the strike keeper, the movable retaining part, both confirm release within the
 * pickup interval. Record the proof and keep the original pulse end time. The door can still
 * be closed.
 */
static bool ev_PICK_OK(const struct scan *x)
{
    return x->pickup_in_time && x->current_in_range && x->keeper_released && x->feedback_valid;
}

/* Release feedback monitor | Level
 * After pickup was confirmed, a required measurement goes invalid or indicates an unexpected
 * loss of drive while still commanded ON. Samples belong to the current pulse. Normal decay
 * after a commanded cut belongs to OFF_CHECK.
 */
static bool ev_DRIVE_LOST(const struct scan *x)
{
    return !x->feedback_valid || !x->current_in_range || !x->keeper_released;
}

/* Credential or operator adapter | Edge
 * A fresh, correctly addressed first credential or explicit indoor or permitted phone command
 * arrives. Deliver one candidate to IDLE. The admission guard can still reject a barred or
 * busy source. An answer action is never a release request.
 */
static bool ev_REQUEST(const struct scan *x)
{
    return x->request_arrived && x->request_current;
}

/* Authorization timer | Deadline
 * The total request window has expired in VERIFY, SECOND or POLICY. Start the timer once on
 * A02, nominally for 10 s. Asking for another factor does not extend it. OFFER checks the same
 * deadline during arbitration.
 */
static bool ev_AUTH_DUE(const struct scan *x)
{
    return due(x->now, x->auth_by);
}

/* Credential verifier | Result
 * The verifier completes for this request and reports failed evidence. A callback with the
 * wrong transaction ID is discarded before this test. The controller records a failure without
 * revealing sensitive details outside.
 */
static bool ev_PROOF_BAD(const struct scan *x)
{
    return x->proof_result && x->proof_bound && !x->proof_valid;
}

/* Credential verifier | Result
 * This factor is valid for the pending transaction. If policy still requires a distinct second
 * factor, ask for it. Otherwise move to policy evaluation. Successful identification alone
 * cannot release the strike.
 */
static bool ev_PROOF_OK(const struct scan *x)
{
    return x->proof_result && x->proof_bound && x->proof_valid;
}

/* Second-factor adapter | Edge
 * Another credential arrives during SECOND for the live transaction. Compare principal and
 * method with the expected independent factor. A mismatch is denied. A match returns to VERIFY
 * so the second proof itself is checked.
 */
static bool ev_NEXT_PROOF(const struct scan *x)
{
    return x->second_arrived && x->second_request_current;
}

/* Access policy engine | Result
 * The current policy evaluation returned deny or indeterminate. Reasons can include
 * revocation, the wrong door, an invalid schedule or a missing factor. Failure to return any
 * decision eventually hits AUTH_DUE.
 */
static bool ev_POLICY_NO(const struct scan *x)
{
    return x->policy_result && x->policy_bound && !x->policy_allow;
}

/* Access policy engine | Result
 * The live evaluation explicitly approves all required factors, role, door and time
 * conditions. Create a short one-use offer. Check its current validity again in the next scan.
 */
static bool ev_POLICY_YES(const struct scan *x)
{
    return x->policy_result && x->policy_bound && x->policy_allow;
}

/* Joint authorization and strike arbiter | Decision
 * An offer exists but at least one final check fails. Examples include expiry, a door edge,
 * lost network trust or a failed audit reservation. Destroy the offer immediately. G2 takes
 * precedence if leaving RUN.
 */
static bool ev_REFUSE(const struct scan *x)
{
    return x->a == A_OFFER && !ev_PULSE_START(x);
}

/* Denial display timer | Deadline
 * The generic failure message has been visible for its allotted time, nominally 1 s. Return to
 * IDLE. Retain rate limits and audit history after the display clears.
 */
static bool ev_NOTICE_DUE(const struct scan *x)
{
    return due(x->now, x->notice_by);
}

/* Module registry | Level
 * The installed reader is configured, power is available and no quarantine remains. Open a
 * fresh driver generation and start probing. Apply this per RFID, keypad or fingerprint
 * instance.
 */
static bool ev_ENABLE(const struct scan *x)
{
    return x->reader_enabled && x->reader_budget && !x->reader_quarantined;
}

/* Reader probe | Deadline / result
 * Identity, protocol, capability or self-test failed, or no result arrived before the probe
 * deadline, nominally 2 s. Count the failure against this reader and schedule backoff.
 */
static bool ev_PROBE_FAIL(const struct scan *x)
{
    return x->probe_failed || due(x->now, x->probe_by);
}

/* Reader probe | Result
 * The expected reader responded correctly before timeout. Wait for a neutral input before
 * arming it so an already held card or finger does not start another request.
 */
static bool ev_PROBE_OK(const struct scan *x)
{
    return x->probe_complete && x->identity_ok && x->self_test_ok && before(x->now, x->probe_by);
}

/* Reader health monitor | Level / deadline
 * An expected module disappears, fails I/O, misses three heartbeats or stalls while capturing
 * input. Invalidate this reader’s unfinished evidence and retry within budget. This is
 * different from a user presenting poor evidence.
 */
static bool ev_READER_BAD(const struct scan *x)
{
    return !x->reader_present || x->reader_io_error || x->missed_reader_beats >= 3 || (x->r ==
           R_CAPTURE && due(x->now, x->capture_by));
}

/* Reader input adapter | Edge
 * A card enters the field, a finger touches the sensor or PIN input begins after a neutral
 * interval. Begin capture only once for this presentation. Rearm after release.
 */
static bool ev_PRESENT(const struct scan *x)
{
    return x->reader_armed && x->input_active && !x->input_was_active;
}

/* Capture quality checks | Result
 * Capture finished, but the sample is malformed, incomplete in format or below the quality
 * threshold. Clear it and prompt for a fresh attempt. A well-formed credential can still fail
 * later in VERIFY.
 */
static bool ev_INPUT_BAD(const struct scan *x)
{
    return x->sample_complete && !x->sample_usable;
}

/* Capture quality checks | Result
 * A complete, current sample is available. Pass it to REQUEST for an idle transaction or
 * NEXT_PROOF for an expected second factor. A usable sample says nothing yet about the owner’s
 * access rights.
 */
static bool ev_SAMPLE_OK(const struct scan *x)
{
    return x->sample_complete && x->sample_usable;
}

/* Per-instance retry timers | Deadline
 * This reader, camera, codec or connection has reached its own retry time. R, V and B check
 * their separate retry budgets. N starts a new handshake if still enabled. A camera timer must
 * never wake a reader.
 */
static bool ev_RETRY_DUE(const struct scan *x, enum region owner)
{
    return due(x->now, x->retry_by[owner]);
}

/* Authorized repair control | Edge
 * After isolation, a technician confirms repair and authorizes a new probe. Clear this
 * quarantine and retry counter only as part of the tested reset. A card presentation cannot
 * clear it.
 */
static bool ev_READER_RESET(const struct scan *x)
{
    return x->reader_reset_request && x->repair_authorized && x->reader_repaired;
}

/* Exterior button filter | Edge
 * A released button becomes stably pressed, nominally after 30 ms. The adapter supplies the
 * current and previous debounced values. Holding the button creates no new edge. A repeat
 * during ringing or conversation never extends the session.
 */
static bool ev_BELL(const struct scan *x)
{
    return x->bell_down && !x->bell_was_down && x->bell_budget_ok;
}

/* Indoor controls | Edge
 * The resident asks to see the outdoor camera while idle, and local viewing is allowed. Start
 * a bounded local preview with no conversation microphone or phone stream.
 */
static bool ev_PREVIEW(const struct scan *x)
{
    return x->preview_request && x->indoor_verified && x->video_allowed;
}

/* Preview supervisor | Edge / deadline
 * The viewer cancels, the camera becomes unavailable, permission is withdrawn or the preview
 * expires, nominally after 60 s. Remove demand and clear the visible image.
 */
static bool ev_VIEW_END(const struct scan *x)
{
    return x->preview_cancel || !x->video_allowed || x->camera_failed || due(x->now, x->view_by);
}

/* Call supervisor | Edge / deadline
 * While ringing, cancellation, global decline or ring timeout ends the invitation. During a
 * call, hangup, revocation or talk timeout ends the route. At the exact ring deadline a
 * simultaneous answer loses. A phone-only decline need not end the local invitation.
 */
static bool ev_CALL_END(const struct scan *x)
{
    return x->call_cancel || x->session_revoked || (x->c == C_RINGING ? (x->global_decline ||
           due(x->now, x->ring_by)) : (x->hangup || due(x->now, x->talk_by)));
}

/* Indoor answer control | Edge
 * The indoor user accepts this exact ringing session and an indoor audio route is available.
 * Cancel the phone invitation. Local acceptance wins a simultaneous valid phone answer because
 * C06 precedes C07.
 */
static bool ev_ANSWER_LOCAL(const struct scan *x)
{
    return x->local_answer && x->local_session_ok && x->local_audio_ok;
}

/* Paired phone adapter | Edge
 * The paired phone accepts the current invitation over a still-trusted link. Check the call ID
 * and expiry. A delayed answer for an earlier visitor cannot claim the route.
 */
static bool ev_ANSWER_PHONE(const struct scan *x)
{
    return x->phone_answer && x->invitation_live && x->remote_trusted && x->n == N_UP &&
           x->phone_audio_ok;
}

/* Endpoint monitor | Level
 * The active conversation endpoint is no longer usable, or codec recovery is exhausted.
 * Immediately stop routing and end the affected call. A remote disconnect alone does not end
 * an indoor conversation.
 */
static bool ev_ROUTE_LOST(const struct scan *x)
{
    return x->audio_failed || (x->c == C_PHONE ? (!x->remote_trusted || x->n != N_UP ||
           !x->phone_audio_ok) : !x->local_audio_ok);
}

/* Session cleanup timer | Deadline
 * ENDING has reached its cleanup bound, nominally 1 s. Keep outputs muted and quarantine
 * resources that have not safely drained. If isolation is unproven, escalate instead of
 * reusing their buffers.
 */
static bool ev_DRAIN_DUE(const struct scan *x)
{
    return due(x->now, x->drain_by);
}

/* Session cleanup worker | Level
 * Before the deadline, every participating stream is isolated and no old buffer is in use.
 * Retire the session ID. A late callback for this visitor is discarded.
 */
static bool ev_DRAIN_OK(const struct scan *x)
{
    return x->streams_isolated && x->buffers_safe && before(x->now, x->drain_by);
}

/* Video demand manager | Level
 * A permitted local preview, ringing session, local call or video-enabled phone call needs a
 * camera. The allowed sink and power budget must be available. In OFF request one camera start
 * for this generation.
 */
static bool ev_VIDEO_ON(const struct scan *x)
{
    return video_wanted(x) && !x->video_quarantined;
}

/* Video demand manager | Level
 * The final permitted viewer disappeared, privacy or power withdrew permission, or the camera
 * was isolated. Blank the sinks immediately. While running, drain the current borrow before
 * stopping the driver.
 */
static bool ev_VIDEO_OFF(const struct scan *x)
{
    return !video_wanted(x) || x->video_quarantined;
}

/* Camera driver and watchdog | Deadline / result
 * Startup failed or took too long, read returned an error, a frame was invalid or no valid
 * frame arrived by the gap deadline. NO_FRAME alone is temporary absence. It does not restart
 * the frame timer.
 */
static bool ev_VIDEO_BAD(const struct scan *x)
{
    return x->video_error || x->malformed_frame || (x->v == V_START ? due(x->now,
           x->video_start_by) : due(x->now, x->frame_by));
}

/* Camera start callback | Result
 * The selected camera generation initialized before the startup deadline. Enter STREAM and arm
 * the first-frame deadline. Starting the camera and receiving its first image are separate
 * steps.
 */
static bool ev_VIDEO_READY(const struct scan *x)
{
    return x->camera_started && x->camera_generation_ok && before(x->now, x->video_start_by);
}

/* Camera read adapter | Result
 * A successful read produced a valid current frame. Deliver only to allowed sinks and pair the
 * successful read with exactly one release, even if discarded. A successful frame is a
 * self-loop that refreshes the gap timer.
 */
static bool ev_FRAME(const struct scan *x)
{
    return x->read_succeeded && x->frame_valid && x->camera_generation_ok && before(x->now,
           x->frame_by);
}

/* Camera stop watchdog | Deadline
 * STOP reaches its deadline before the driver and all consumers have finished. Fence hardware
 * access and isolate the camera. Do not reuse memory while hardware might still be writing to
 * it.
 */
static bool ev_VIDEO_STUCK(const struct scan *x)
{
    return due(x->now, x->video_stop_by);
}

/* Camera cleanup worker | Result
 * The started camera is stopped, all borrowed frames released and the old generation isolated.
 * Return to OFF on normal shutdown. Enter RETRY only if a retry was requested and demand still
 * exists.
 */
static bool ev_VIDEO_STOPPED(const struct scan *x)
{
    return x->camera_stopped && x->no_borrow && x->video_fenced && before(x->now,
           x->video_stop_by);
}

/* Authorized camera repair | Edge
 * A service test confirms isolation and camera health after a terminal failure. Clear the
 * quarantine and go to OFF. Only a later valid video demand can start it again.
 */
static bool ev_VIDEO_RESET(const struct scan *x)
{
    return x->camera_reset_request && x->repair_authorized && x->video_fenced &&
           x->camera_test_ok;
}

/* Conversation router | Level
 * The resident or phone answered and the selected pair of endpoints is authorized. Open the
 * codec in mute. Ringing and local preview do not activate conversational microphones.
 */
static bool ev_AUDIO_ON(const struct scan *x)
{
    return audio_wanted(x) && !x->audio_quarantined;
}

/* Conversation router | Level
 * The call ended, consent was revoked, the endpoint changed or the route became unsafe. Mute
 * first, then drain old samples. Never send audio collected for the old session into the new
 * one.
 */
static bool ev_AUDIO_OFF(const struct scan *x)
{
    return !audio_wanted(x) || x->audio_route_changed || x->audio_quarantined;
}

/* Codec and buffer monitor | Deadline / result
 * Codec initialization failed, the startup deadline expired, a required stream stopped
 * advancing or the rolling error budget was reached. Mute and attempt bounded recovery on the
 * same route.
 */
static bool ev_AUDIO_BAD(const struct scan *x)
{
    return x->codec_error || (x->b == B_START ? due(x->now, x->audio_start_by) : (due(x->now,
           x->samples_by) || x->buffer_errors_1s >= 3));
}

/* Codec start callback | Result
 * The correct generation has working capture and playback in both directions. Unmute only the
 * selected indoor or phone route. AUDIO_OFF and AUDIO_BAD take priority on the same scan.
 */
static bool ev_AUDIO_READY(const struct scan *x)
{
    return x->codec_started && x->both_paths_ready && x->audio_generation_ok && before(x->now,
           x->audio_start_by);
}

/* Codec stop watchdog | Deadline
 * The audio driver did not complete its stop and buffer fencing in time. Keep the hardware
 * muted and quarantine it. Failure to isolate hardware also requires a system-level fault.
 */
static bool ev_AUDIO_STUCK(const struct scan *x)
{
    return due(x->now, x->audio_stop_by);
}

/* Audio cleanup worker | Result
 * All sample queues are empty, hardware has stopped and the previous route can no longer
 * produce data. Retire it and remain MUTED until a new authorized route exists.
 */
static bool ev_AUDIO_STOPPED(const struct scan *x)
{
    return x->codec_stopped && x->audio_fenced && x->queues_empty && before(x->now,
           x->audio_stop_by);
}

/* Authorized codec repair | Edge
 * A service test verifies the isolated codec is healthy in both directions. A technician
 * authorizes a reset. Return to MUTED without reopening a conversation.
 */
static bool ev_AUDIO_RESET(const struct scan *x)
{
    return x->codec_reset_request && x->repair_authorized && x->audio_fenced && x->audio_test_ok;
}

/* Network capability manager | Level
 * Phone service is enabled, a valid pairing exists and the power profile permits networking.
 * Begin an authenticated handshake. This event alone gives no remote privileges.
 */
static bool ev_NET_ENABLE(const struct scan *x)
{
    return x->network_enabled && x->paired && x->network_power;
}

/* Network capability manager | Level
 * Pairing, operator configuration or power policy disables networking. Close any connection,
 * cancel remote work and suppress retries until the capability returns.
 */
static bool ev_NET_DISABLE(const struct scan *x)
{
    return !ev_NET_ENABLE(x);
}

/* Transport health monitor | Deadline / result
 * A connection attempt fails or times out, an established link loses trust, transport fails or
 * three heartbeats are missed. Revoke dependent phone offers in this same scan. Retry only
 * with a fresh handshake.
 */
static bool ev_NET_FAIL(const struct scan *x)
{
    return x->transport_error || (x->n == N_CONNECT ? (x->handshake_denied || due(x->now,
           x->connect_by)) : (!x->remote_trusted || x->missed_beats >= 3));
}

/* Handshake callback | Result
 * The authenticated connection is bound to the intended device and peer before timeout. Start
 * heartbeat supervision and fresh message sequencing. Merely joining Wi-Fi cannot generate
 * this event.
 */
static bool ev_NET_OK(const struct scan *x)
{
    return x->handshake_complete && x->remote_trusted && x->peer_bound && before(x->now,
           x->connect_by);
}

/* Phone message validator | Edge
 * An incoming command fails authenticity, sequence, freshness, session binding or scope
 * checks. Drop and rate-limit it. A bad message does not automatically mean the network link
 * is down.
 */
static bool ev_BAD_MESSAGE(const struct scan *x)
{
    return x->message_arrived && (!x->message_valid || !x->message_fresh || !x->message_scoped);
}

/* Phone message validator | Edge
 * One valid message arrived for this session. Decode an allowed answer, hangup or separately
 * authorized request and pass it to its owner. No incoming message can assert PULSE_START.
 */
static bool ev_PHONE_MSG(const struct scan *x)
{
    return x->message_arrived && x->message_valid && x->message_fresh && x->message_scoped &&
           x->remote_trusted;
}

/* Panel supervisor | Level / deadline
 * A display diagnostic fails, an input sticks or an awake panel misses its progress deadline.
 * Invalidate UI commands and use the independent indicator. Do not mistake a deliberately
 * sleeping display for a failed one.
 */
static bool ev_PANEL_BAD(const struct scan *x)
{
    return x->panel_fault || x->touch_stuck || (x->panel_awake && due(x->now, x->panel_by));
}

/* Alarm presentation logic | Level
 * An alarm requires local attention or the supervisor is entering BLOCKED. Wake the display or
 * open diagnostics. In a live view the persistent banner remains visible without changing the
 * video route.
 */
static bool ev_ALERT_VIEW(const struct scan *x)
{
    return x->alarm_needs_display || x->s_next == S_BLOCKED;
}

/* Session presentation logic | Level
 * A live preview, invitation or conversation needs the session screen. A blocking alert can
 * retain the diagnostics page. The state of the display never authorizes a release.
 */
static bool ev_CALL_VIEW(const struct scan *x)
{
    return view_active(x) && !x->blocking_alert;
}

/* Indoor key filter | Edge
 * A fresh debounced indoor tap or key wakes the idle panel. Consume the waking input. Require
 * release before a new press can operate a displayed control.
 */
static bool ev_WAKE(const struct scan *x)
{
    return x->wake_edge && x->panel_input_ok;
}

/* Indoor navigation | Edge
 * The resident selects the status page from HOME. Show supply, charge, connected modules, door
 * evidence and incidents. This does not grant permission to edit settings.
 */
static bool ev_DETAILS(const struct scan *x)
{
    return x->details_edge && x->panel_input_ok;
}

/* Home-screen inactivity timer | Deadline
 * No accepted user activity occurred before the inactivity deadline, nominally 30 s. Dim the
 * home screen. An incoming alarm or active call has higher priority.
 */
static bool ev_UI_DUE(const struct scan *x)
{
    return due(x->now, x->ui_by);
}

/* Session presentation logic | Level
 * The current preview or call is no longer active or operation is ending. Remove old pixels
 * and controls immediately. This is a UI consequence, distinct from the call controller’s
 * VIEW_END event.
 */
static bool ev_VIEW_CLOSED(const struct scan *x)
{
    return !view_active(x) || !running(x->s_next);
}

/* Indoor command adapter | Edge
 * A deliberate press is valid for this screen, refreshed session and resident. Emit the
 * corresponding answer, hangup or credential request. An old touch must not apply to the next
 * screen.
 */
static bool ev_UI_COMMAND(const struct scan *x)
{
    return x->ui_action && x->panel_input_ok && x->ui_session_ok && x->indoor_verified;
}

/* Indoor navigation | Edge
 * The resident leaves STATUS while no blocking alert requires it. Return to HOME. Navigation
 * cannot silence, acknowledge or clear any fault.
 */
static bool ev_BACK(const struct scan *x)
{
    return x->back_edge && x->panel_input_ok && !x->blocking_alert;
}

/* Indoor incident selection | Edge
 * The operator selects one displayed incident and presses acknowledge. Send its exact incident
 * ID to the matching fault instance. This is the UI input stage, before the fault machine
 * accepts ACK.
 */
static bool ev_ACK_KEY(const struct scan *x)
{
    return x->ack_edge && x->panel_input_ok && x->operator_can_ack && x->incident_selected;
}

/* Panel service test | Edge
 * The panel has passed its service test and all controls are neutral. On authorized reset
 * discard stale touches and redraw HOME before accepting commands.
 */
static bool ev_PANEL_RESET(const struct scan *x)
{
    return x->panel_reset_request && x->repair_authorized && x->panel_test_ok &&
           x->controls_released;
}

/* One fault detector per device | Level
 * The specific detector reports a qualified problem, or an active incident was recovered at
 * boot. For example, missed strike pickup raises E11. ASSERT starts or reopens its incident.
 * Every other detector still runs independently.
 */
static bool ev_ASSERT(const struct scan *x)
{
    return x->cause_active || x->restored_active;
}

/* Persistent incident journal | Result
 * Boot recovery finds a remembered manual incident whose physical cause is already absent.
 * Restore its restriction in LATCHED before enabling entry, without inventing a new sensor
 * failure.
 */
static bool ev_RESTORE(const struct scan *x)
{
    return x->retained_latch && !x->cause_active && !x->restored_active;
}

/* Cause-specific recovery test | Level
 * The actual cause has been absent continuously for the required dwell and the recovery check
 * passes. An automatic incident clears. A manual incident moves to LATCHED and retains its
 * restriction.
 */
static bool ev_CAUSE_GONE(const struct scan *x)
{
    return !x->cause_active && !x->restored_active && x->recovery_test_ok && due(x->now,
           x->clear_by);
}

/* Incident command validator | Edge
 * An authorized acknowledgement arrives for the exact active incident. Silence only the
 * permitted reminder. Keep the visible indication, restriction and original fault history.
 */
static bool ev_ACK(const struct scan *x)
{
    return x->ack_arrived && x->incident_matches && x->operator_can_ack;
}

/* Alarm reminder manager | Edge / deadline
 * An acknowledged incident worsened or its reminder interval expired while still active.
 * Return to ACTIVE and resume the permitted annunciation. A stable CAUSE_GONE takes
 * precedence.
 */
static bool ev_ESCALATE(const struct scan *x)
{
    return x->severity_rose || due(x->now, x->remind_by);
}

/* Authorized local service reset | Edge
 * After the physical repair, successful test and stable dwell, a local operator clears this
 * specific retained incident. Require durable clearance before removing its mask. A returning
 * cause takes precedence.
 */
static bool ev_CLEAR_KEY(const struct scan *x)
{
    return x->clear_request && x->incident_matches && x->repair_authorized && x->present_local &&
           ev_CAUSE_GONE(x) && x->clearance_saved;
}

/* Service session manager | Level
 * The supervisor already owns exclusive maintenance mode and the local operator session is
 * still valid. Open the service menu and arm its lifetime. This follows ADMIN_ENTER or
 * REPAIR_ENTER.
 */
static bool ev_SERVICE_OPEN(const struct scan *x)
{
    return x->s == S_MAINT && x->s_next == S_MAINT && x->operator_trusted &&
           x->service_session_valid;
}

/* Service menu | Edge
 * An authorized operator chooses enrollment, revocation or settings. Work on a separate
 * versioned draft. Do not modify the active access policy while collecting input.
 */
static bool ev_EDIT(const struct scan *x)
{
    return x->edit_request && x->can_edit && x->service_session_valid;
}

/* Update coordinator | Edge
 * A permitted operator requests an update with stable mains, a safe inactive slot and enough
 * session time. Begin staging there. This request alone never marks an image bootable.
 */
static bool ev_UPDATE(const struct scan *x)
{
    return x->update_request && x->can_update && x->service_session_valid && x->p == P_LINE &&
           x->inactive_ready && x->update_time_ok;
}

/* Service menu | Edge
 * The operator chooses to leave the menu and no write is underway. Move to FINISH and signal
 * the supervisor. A cancellation during a transaction must use the separate write-fencing
 * path.
 */
static bool ev_EXIT_KEY(const struct scan *x)
{
    return x->exit_pressed && !x->write_pending;
}

/* Draft validator | Deadline / result
 * The edit was cancelled, failed validation or exceeded its time window. Erase staged secrets
 * and return to the menu while preserving the active version.
 */
static bool ev_EDIT_BAD(const struct scan *x)
{
    return x->edit_cancel || x->draft_invalid || due(x->now, x->draft_by);
}

/* Draft validator | Result
 * The proposed change passes validation and the operator explicitly confirms it before expiry.
 * Begin the journal write. A successful edit validation is still not a durable change.
 */
static bool ev_EDIT_OK(const struct scan *x)
{
    return x->draft_valid && x->edit_confirmed && before(x->now, x->draft_by);
}

/* Configuration storage | Deadline / result
 * The storage write failed, readback disagreed or the commit deadline arrived without proof of
 * success. Preserve the previous verified copy and raise E20. Uncertain persistence must not
 * authorize new entry.
 */
static bool ev_WRITE_BAD(const struct scan *x)
{
    return x->write_error || x->readback_mismatch || due(x->now, x->write_by);
}

/* Configuration storage | Result
 * The new journal entry is durable and its readback matches before timeout. Record the new
 * version and exit to a verified reboot. Previously issued permissions must not cross policy
 * versions.
 */
static bool ev_WRITE_OK(const struct scan *x)
{
    return x->write_durable && x->readback_verified && before(x->now, x->write_by);
}

/* Image staging worker | Deadline / result
 * The image fails origin, version, hardware-target or readback checks, transfer is
 * interrupted, or staging expires. Invalidate the candidate and keep the previous verified
 * image. A later boot failure uses TRIAL_BAD or TRIAL_FAIL.
 */
static bool ev_UPDATE_BAD(const struct scan *x)
{
    return x->package_rejected || x->stage_interrupted || due(x->now, x->stage_by);
}

/* Image staging worker | Result
 * Manifest, signature, target, version and programmed contents have been verified before
 * expiry. Mark one trial atomically and request reboot. Confirm the new firmware only after
 * its mandatory startup tests.
 */
static bool ev_UPDATE_OK(const struct scan *x)
{
    return x->manifest_valid && x->image_verified && x->slot_readback_ok && before(x->now,
           x->stage_by);
}

/* Service transaction completion | Level
 * FINISH keeps requesting SERVICE_EXIT until the supervisor leaves maintenance. If the message
 * has not arrived yet, M11 repeats it without rewriting flash. On acceptance S18 leaves MAINT
 * and G5 returns the service machine to IDLE.
 */
static bool ev_EXIT_PENDING(const struct scan *x)
{
    return x->s == S_MAINT && x->m == M_FINISH;
}

/* First match wins. Shared overrides are applied before the local switch.
 * Where a single event has several branches, its guard is shown after &&. */
#define TAKE(rule, event_name, target) \
    return (struct choice){(target), #rule, #event_name}

static struct choice select_S(const struct scan *x)
{
    if (ev_RESET(x))
        TAKE(G0, RESET, S_BOOT);
    if (ev_KERNEL_BAD(x))
        TAKE(G1, KERNEL_BAD, S_BOOT);
    switch (x->s) {
    case S_BOOT:
        if (ev_BOOT_FAIL(x))
            TAKE(S01, BOOT_FAIL, S_BLOCKED);
        if (ev_TRIAL_BAD(x))
            TAKE(S02, TRIAL_BAD, S_BOOT);
        if (ev_IMAGE_OK(x))
            TAKE(S03, IMAGE_OK, S_TEST);
        break;
    case S_TEST:
        if (ev_TRIAL_FAIL(x))
            TAKE(S04, TRIAL_FAIL, S_BOOT);
        if (ev_TEST_FAIL(x))
            TAKE(S05, TEST_FAIL, S_BLOCKED);
        if (ev_TEST_DONE(x) && (x->stop_mask))
            TAKE(S06, TEST_DONE, S_BLOCKED);
        if (ev_TEST_DONE(x) && (!x->stop_mask && (x->entry_mask || x->warn_mask)))
            TAKE(S07, TEST_DONE, S_LIMITED);
        if (ev_TEST_DONE(x) && (!x->stop_mask && !x->entry_mask && !x->warn_mask))
            TAKE(S08, TEST_DONE, S_NORMAL);
        break;
    case S_NORMAL:
        if (ev_STOP_SET(x))
            TAKE(S09, STOP_SET, S_BLOCKED);
        if (ev_ADMIN_ENTER(x))
            TAKE(S10, ADMIN_ENTER, S_MAINT);
        if (ev_WARN_SET(x))
            TAKE(S11, WARN_SET, S_LIMITED);
        break;
    case S_LIMITED:
        if (ev_STOP_SET(x))
            TAKE(S12, STOP_SET, S_BLOCKED);
        if (ev_ADMIN_ENTER(x))
            TAKE(S13, ADMIN_ENTER, S_MAINT);
        if (ev_WARN_CLEAR(x))
            TAKE(S14, WARN_CLEAR, S_NORMAL);
        break;
    case S_BLOCKED:
        if (ev_REPAIR_ENTER(x))
            TAKE(S15, REPAIR_ENTER, S_MAINT);
        if (ev_RETEST(x))
            TAKE(S16, RETEST, S_BOOT);
        break;
    case S_MAINT:
        if (ev_SERVICE_ABORT(x))
            TAKE(S17, SERVICE_ABORT, S_BLOCKED);
        if (ev_SERVICE_EXIT(x))
            TAKE(S18, SERVICE_EXIT, S_BOOT);
        break;
    default: TAKE(G1, KERNEL_BAD, S_BOOT);
    }
    TAKE(HOLD, OTHERWISE, x->s);
}

static struct choice select_P(const struct scan *x)
{
    if (ev_RESET(x))
        TAKE(G0, RESET, P_SENSE);
    if (ev_KERNEL_BAD(x))
        TAKE(G1, KERNEL_BAD, P_SENSE);
    switch (x->p) {
    case P_SENSE:
        if (ev_P_CRIT(x))
            TAKE(P01, P_CRIT, P_CRITICAL);
        if (ev_P_LOW(x))
            TAKE(P02, P_LOW, P_LOW);
        if (ev_P_BAT(x))
            TAKE(P03, P_BAT, P_BATTERY);
        if (ev_P_LINE(x))
            TAKE(P04, P_LINE, P_LINE);
        break;
    case P_LINE:
        if (ev_P_CRIT(x))
            TAKE(P05, P_CRIT, P_CRITICAL);
        if (ev_P_LOW(x))
            TAKE(P06, P_LOW, P_LOW);
        if (ev_P_BAT(x))
            TAKE(P07, P_BAT, P_BATTERY);
        break;
    case P_BATTERY:
        if (ev_P_CRIT(x))
            TAKE(P08, P_CRIT, P_CRITICAL);
        if (ev_P_LOW(x))
            TAKE(P09, P_LOW, P_LOW);
        if (ev_P_LINE(x))
            TAKE(P10, P_LINE, P_LINE);
        break;
    case P_LOW:
        if (ev_P_CRIT(x))
            TAKE(P11, P_CRIT, P_CRITICAL);
        if (ev_P_BAT(x))
            TAKE(P12, P_BAT, P_BATTERY);
        if (ev_P_LINE(x))
            TAKE(P13, P_LINE, P_LINE);
        break;
    case P_CRITICAL:
        if (ev_P_STABLE(x))
            TAKE(P14, P_STABLE, P_SENSE);
        break;
    default: TAKE(G1, KERNEL_BAD, P_SENSE);
    }
    TAKE(HOLD, OTHERWISE, x->p);
}

static struct choice select_D(const struct scan *x)
{
    if (ev_RESET(x))
        TAKE(G0, RESET, D_UNKNOWN);
    if (ev_KERNEL_BAD(x))
        TAKE(G1, KERNEL_BAD, D_UNKNOWN);
    switch (x->d) {
    case D_UNKNOWN:
        if (ev_LEAF_CLOSED(x))
            TAKE(D01, LEAF_CLOSED, D_CLOSED);
        if (ev_LEAF_OPEN(x))
            TAKE(D02, LEAF_OPEN, D_UNEXPLAINED);
        break;
    case D_CLOSED:
        if (ev_CONTACT_BAD(x))
            TAKE(D03, CONTACT_BAD, D_UNKNOWN);
        if (ev_LEAF_OPEN(x) && (x->passage_evidence))
            TAKE(D04, LEAF_OPEN, D_PASSAGE);
        if (ev_LEAF_OPEN(x) && (!x->passage_evidence))
            TAKE(D05, LEAF_OPEN, D_UNEXPLAINED);
        break;
    case D_PASSAGE:
        if (ev_CONTACT_BAD(x))
            TAKE(D06, CONTACT_BAD, D_UNKNOWN);
        if (ev_LEAF_CLOSED(x))
            TAKE(D07, LEAF_CLOSED, D_CLOSED);
        if (ev_HELD_DUE(x))
            TAKE(D08, HELD_DUE, D_HELD);
        break;
    case D_UNEXPLAINED:
        if (ev_CONTACT_BAD(x))
            TAKE(D09, CONTACT_BAD, D_UNKNOWN);
        if (ev_LEAF_CLOSED(x))
            TAKE(D10, LEAF_CLOSED, D_CLOSED);
        if (ev_HELD_DUE(x))
            TAKE(D11, HELD_DUE, D_HELD);
        break;
    case D_HELD:
        if (ev_CONTACT_BAD(x))
            TAKE(D12, CONTACT_BAD, D_UNKNOWN);
        if (ev_LEAF_CLOSED(x))
            TAKE(D13, LEAF_CLOSED, D_CLOSED);
        break;
    default: TAKE(G1, KERNEL_BAD, D_UNKNOWN);
    }
    TAKE(HOLD, OTHERWISE, x->d);
}

static struct choice select_L(const struct scan *x)
{
    if (ev_RESET(x))
        TAKE(G0, RESET, L_INHIBIT);
    if (ev_KERNEL_BAD(x))
        TAKE(G1, KERNEL_BAD, L_INHIBIT);
    if (ev_TRIP(x))
        TAKE(G3, TRIP, L_INHIBIT);
    switch (x->l) {
    case L_INHIBIT:
        if (ev_DRIVE_SAFE(x))
            TAKE(L01, DRIVE_SAFE, L_OFF_CHECK);
        break;
    case L_OFF_CHECK:
        if (ev_OFF_DUE(x))
            TAKE(L02, OFF_DUE, L_INHIBIT);
        if (ev_OFF_OK(x))
            TAKE(L03, OFF_OK, L_WAIT_SECURE);
        break;
    case L_WAIT_SECURE:
        if (ev_SECURE_DUE(x))
            TAKE(L04, SECURE_DUE, L_INHIBIT);
        if (ev_SECURE_OK(x))
            TAKE(L05, SECURE_OK, L_READY);
        break;
    case L_READY:
        if (ev_SECURE_LOST(x))
            TAKE(L06, SECURE_LOST, L_WAIT_SECURE);
        if (ev_PULSE_START(x))
            TAKE(L07, PULSE_START, L_PICKUP);
        break;
    case L_PICKUP:
        if (ev_CUT(x))
            TAKE(L08, CUT, L_OFF_CHECK);
        if (ev_PICK_DUE(x))
            TAKE(L09, PICK_DUE, L_INHIBIT);
        if (ev_PICK_OK(x))
            TAKE(L10, PICK_OK, L_RELEASED);
        break;
    case L_RELEASED:
        if (ev_DRIVE_LOST(x))
            TAKE(L11, DRIVE_LOST, L_INHIBIT);
        if (ev_CUT(x))
            TAKE(L12, CUT, L_OFF_CHECK);
        break;
    default: TAKE(G1, KERNEL_BAD, L_INHIBIT);
    }
    TAKE(HOLD, OTHERWISE, x->l);
}

static struct choice select_A(const struct scan *x)
{
    if (ev_RESET(x))
        TAKE(G0, RESET, A_IDLE);
    if (ev_KERNEL_BAD(x))
        TAKE(G1, KERNEL_BAD, A_IDLE);
    if (ev_RUN_LOST(x))
        TAKE(G2, RUN_LOST, A_IDLE);
    if (ev_CONTEXT_LOST(x) && (x->a == A_VERIFY || x->a == A_SECOND || x->a == A_POLICY))
        TAKE(G4, CONTEXT_LOST, A_DENIED);
    switch (x->a) {
    case A_IDLE:
        if (ev_REQUEST(x) && (!admissible(x)))
            TAKE(A01, REQUEST, A_IDLE);
        if (ev_REQUEST(x) && (admissible(x)))
            TAKE(A02, REQUEST, A_VERIFY);
        break;
    case A_VERIFY:
        if (ev_AUTH_DUE(x))
            TAKE(A03, AUTH_DUE, A_DENIED);
        if (ev_PROOF_BAD(x))
            TAKE(A04, PROOF_BAD, A_DENIED);
        if (ev_PROOF_OK(x) && (x->more_factors))
            TAKE(A05, PROOF_OK, A_SECOND);
        if (ev_PROOF_OK(x) && (!x->more_factors))
            TAKE(A06, PROOF_OK, A_POLICY);
        break;
    case A_SECOND:
        if (ev_AUTH_DUE(x))
            TAKE(A07, AUTH_DUE, A_DENIED);
        if (ev_NEXT_PROOF(x) && (!x->second_matches))
            TAKE(A08, NEXT_PROOF, A_DENIED);
        if (ev_NEXT_PROOF(x) && (x->second_matches))
            TAKE(A09, NEXT_PROOF, A_VERIFY);
        break;
    case A_POLICY:
        if (ev_AUTH_DUE(x))
            TAKE(A10, AUTH_DUE, A_DENIED);
        if (ev_POLICY_NO(x))
            TAKE(A11, POLICY_NO, A_DENIED);
        if (ev_POLICY_YES(x))
            TAKE(A12, POLICY_YES, A_OFFER);
        break;
    case A_OFFER:
        if (ev_REFUSE(x))
            TAKE(A13, REFUSE, A_DENIED);
        if (ev_PULSE_START(x))
            TAKE(A14, PULSE_START, A_IDLE);
        break;
    case A_DENIED:
        if (ev_NOTICE_DUE(x))
            TAKE(A15, NOTICE_DUE, A_IDLE);
        break;
    default: TAKE(G1, KERNEL_BAD, A_IDLE);
    }
    TAKE(HOLD, OTHERWISE, x->a);
}

static struct choice select_R(const struct scan *x)
{
    if (ev_RESET(x))
        TAKE(G0, RESET, R_OFF);
    if (ev_KERNEL_BAD(x))
        TAKE(G1, KERNEL_BAD, R_OFF);
    if (ev_RUN_LOST(x))
        TAKE(G2, RUN_LOST, R_OFF);
    if (ev_DISABLE(x))
        TAKE(G6, DISABLE, R_OFF);
    switch (x->r) {
    case R_OFF:
        if (ev_ENABLE(x))
            TAKE(R01, ENABLE, R_PROBE);
        break;
    case R_PROBE:
        if (ev_PROBE_FAIL(x))
            TAKE(R02, PROBE_FAIL, R_BACKOFF);
        if (ev_PROBE_OK(x))
            TAKE(R03, PROBE_OK, R_READY);
        break;
    case R_READY:
        if (ev_READER_BAD(x))
            TAKE(R04, READER_BAD, R_BACKOFF);
        if (ev_PRESENT(x))
            TAKE(R05, PRESENT, R_CAPTURE);
        break;
    case R_CAPTURE:
        if (ev_READER_BAD(x))
            TAKE(R06, READER_BAD, R_BACKOFF);
        if (ev_INPUT_BAD(x))
            TAKE(R07, INPUT_BAD, R_READY);
        if (ev_SAMPLE_OK(x))
            TAKE(R08, SAMPLE_OK, R_READY);
        break;
    case R_BACKOFF:
        if (ev_RETRY_DUE(x, R) && (x->reader_exhausted))
            TAKE(R09, RETRY_DUE, R_ISOLATED);
        if (ev_RETRY_DUE(x, R) && (!x->reader_exhausted))
            TAKE(R10, RETRY_DUE, R_PROBE);
        break;
    case R_ISOLATED:
        if (ev_READER_RESET(x))
            TAKE(R11, READER_RESET, R_PROBE);
        break;
    default: TAKE(G1, KERNEL_BAD, R_OFF);
    }
    TAKE(HOLD, OTHERWISE, x->r);
}

static struct choice select_C(const struct scan *x)
{
    if (ev_RESET(x))
        TAKE(G0, RESET, C_IDLE);
    if (ev_KERNEL_BAD(x))
        TAKE(G1, KERNEL_BAD, C_IDLE);
    if (ev_RUN_LOST(x))
        TAKE(G2, RUN_LOST, C_IDLE);
    switch (x->c) {
    case C_IDLE:
        if (ev_BELL(x))
            TAKE(C01, BELL, C_RINGING);
        if (ev_PREVIEW(x))
            TAKE(C02, PREVIEW, C_VIEW);
        break;
    case C_VIEW:
        if (ev_VIEW_END(x))
            TAKE(C03, VIEW_END, C_IDLE);
        if (ev_BELL(x))
            TAKE(C04, BELL, C_RINGING);
        break;
    case C_RINGING:
        if (ev_CALL_END(x))
            TAKE(C05, CALL_END, C_ENDING);
        if (ev_ANSWER_LOCAL(x))
            TAKE(C06, ANSWER_LOCAL, C_LOCAL);
        if (ev_ANSWER_PHONE(x))
            TAKE(C07, ANSWER_PHONE, C_PHONE);
        if (ev_BELL(x))
            TAKE(C08, BELL, C_RINGING);
        break;
    case C_LOCAL:
        if (ev_CALL_END(x))
            TAKE(C09, CALL_END, C_ENDING);
        if (ev_ROUTE_LOST(x))
            TAKE(C10, ROUTE_LOST, C_ENDING);
        if (ev_BELL(x))
            TAKE(C11, BELL, C_LOCAL);
        break;
    case C_PHONE:
        if (ev_CALL_END(x))
            TAKE(C12, CALL_END, C_ENDING);
        if (ev_ROUTE_LOST(x))
            TAKE(C13, ROUTE_LOST, C_ENDING);
        if (ev_BELL(x))
            TAKE(C14, BELL, C_PHONE);
        break;
    case C_ENDING:
        if (ev_DRAIN_DUE(x))
            TAKE(C15, DRAIN_DUE, C_IDLE);
        if (ev_DRAIN_OK(x))
            TAKE(C16, DRAIN_OK, C_IDLE);
        break;
    default: TAKE(G1, KERNEL_BAD, C_IDLE);
    }
    TAKE(HOLD, OTHERWISE, x->c);
}

static struct choice select_V(const struct scan *x)
{
    if (ev_RESET(x))
        TAKE(G0, RESET, V_OFF);
    if (ev_KERNEL_BAD(x))
        TAKE(G1, KERNEL_BAD, V_OFF);
    if (ev_RUN_LOST(x))
        TAKE(G2, RUN_LOST, V_OFF);
    switch (x->v) {
    case V_OFF:
        if (ev_VIDEO_ON(x))
            TAKE(V01, VIDEO_ON, V_START);
        break;
    case V_START:
        if (ev_VIDEO_OFF(x))
            TAKE(V02, VIDEO_OFF, V_STOP);
        if (ev_VIDEO_BAD(x))
            TAKE(V03, VIDEO_BAD, V_STOP);
        if (ev_VIDEO_READY(x))
            TAKE(V04, VIDEO_READY, V_STREAM);
        break;
    case V_STREAM:
        if (ev_VIDEO_OFF(x))
            TAKE(V05, VIDEO_OFF, V_STOP);
        if (ev_VIDEO_BAD(x))
            TAKE(V06, VIDEO_BAD, V_STOP);
        if (ev_FRAME(x))
            TAKE(V07, FRAME, V_STREAM);
        break;
    case V_STOP:
        if (ev_VIDEO_STUCK(x))
            TAKE(V08, VIDEO_STUCK, V_FAILED);
        if (ev_VIDEO_STOPPED(x) && (!x->retry_requested || !video_wanted(x)))
            TAKE(V09, VIDEO_STOPPED, V_OFF);
        if (ev_VIDEO_STOPPED(x) && (x->retry_requested && video_wanted(x)))
            TAKE(V10, VIDEO_STOPPED, V_RETRY);
        break;
    case V_RETRY:
        if (ev_VIDEO_OFF(x))
            TAKE(V11, VIDEO_OFF, V_OFF);
        if (ev_RETRY_DUE(x, V) && (x->camera_exhausted))
            TAKE(V12, RETRY_DUE, V_FAILED);
        if (ev_RETRY_DUE(x, V) && (!x->camera_exhausted))
            TAKE(V13, RETRY_DUE, V_START);
        break;
    case V_FAILED:
        if (ev_VIDEO_RESET(x))
            TAKE(V14, VIDEO_RESET, V_OFF);
        break;
    default: TAKE(G1, KERNEL_BAD, V_OFF);
    }
    TAKE(HOLD, OTHERWISE, x->v);
}

static struct choice select_B(const struct scan *x)
{
    if (ev_RESET(x))
        TAKE(G0, RESET, B_MUTED);
    if (ev_KERNEL_BAD(x))
        TAKE(G1, KERNEL_BAD, B_MUTED);
    if (ev_RUN_LOST(x))
        TAKE(G2, RUN_LOST, B_MUTED);
    switch (x->b) {
    case B_MUTED:
        if (ev_AUDIO_ON(x))
            TAKE(B01, AUDIO_ON, B_START);
        break;
    case B_START:
        if (ev_AUDIO_OFF(x))
            TAKE(B02, AUDIO_OFF, B_DRAIN);
        if (ev_AUDIO_BAD(x))
            TAKE(B03, AUDIO_BAD, B_RECOVER);
        if (ev_AUDIO_READY(x))
            TAKE(B04, AUDIO_READY, B_TALK);
        break;
    case B_TALK:
        if (ev_AUDIO_OFF(x))
            TAKE(B05, AUDIO_OFF, B_DRAIN);
        if (ev_AUDIO_BAD(x))
            TAKE(B06, AUDIO_BAD, B_RECOVER);
        break;
    case B_RECOVER:
        if (ev_AUDIO_OFF(x))
            TAKE(B07, AUDIO_OFF, B_DRAIN);
        if (ev_RETRY_DUE(x, B) && (x->codec_exhausted))
            TAKE(B08, RETRY_DUE, B_FAILED);
        if (ev_RETRY_DUE(x, B) && (!x->codec_exhausted))
            TAKE(B09, RETRY_DUE, B_START);
        break;
    case B_DRAIN:
        if (ev_AUDIO_STUCK(x))
            TAKE(B10, AUDIO_STUCK, B_FAILED);
        if (ev_AUDIO_STOPPED(x))
            TAKE(B11, AUDIO_STOPPED, B_MUTED);
        break;
    case B_FAILED:
        if (ev_AUDIO_RESET(x))
            TAKE(B12, AUDIO_RESET, B_MUTED);
        break;
    default: TAKE(G1, KERNEL_BAD, B_MUTED);
    }
    TAKE(HOLD, OTHERWISE, x->b);
}

static struct choice select_N(const struct scan *x)
{
    if (ev_RESET(x))
        TAKE(G0, RESET, N_DOWN);
    if (ev_KERNEL_BAD(x))
        TAKE(G1, KERNEL_BAD, N_DOWN);
    if (ev_RUN_LOST(x))
        TAKE(G2, RUN_LOST, N_DOWN);
    switch (x->n) {
    case N_DOWN:
        if (ev_NET_ENABLE(x))
            TAKE(N01, NET_ENABLE, N_CONNECT);
        break;
    case N_CONNECT:
        if (ev_NET_DISABLE(x))
            TAKE(N02, NET_DISABLE, N_DOWN);
        if (ev_NET_FAIL(x))
            TAKE(N03, NET_FAIL, N_BACKOFF);
        if (ev_NET_OK(x))
            TAKE(N04, NET_OK, N_UP);
        break;
    case N_UP:
        if (ev_NET_DISABLE(x))
            TAKE(N05, NET_DISABLE, N_DOWN);
        if (ev_NET_FAIL(x))
            TAKE(N06, NET_FAIL, N_BACKOFF);
        if (ev_BAD_MESSAGE(x))
            TAKE(N07, BAD_MESSAGE, N_UP);
        if (ev_PHONE_MSG(x))
            TAKE(N08, PHONE_MSG, N_UP);
        break;
    case N_BACKOFF:
        if (ev_NET_DISABLE(x))
            TAKE(N09, NET_DISABLE, N_DOWN);
        if (ev_RETRY_DUE(x, N))
            TAKE(N10, RETRY_DUE, N_CONNECT);
        break;
    default: TAKE(G1, KERNEL_BAD, N_DOWN);
    }
    TAKE(HOLD, OTHERWISE, x->n);
}

static struct choice select_U(const struct scan *x)
{
    if (ev_RESET(x))
        TAKE(G0, RESET, U_SLEEP);
    if (ev_KERNEL_BAD(x))
        TAKE(G1, KERNEL_BAD, U_SLEEP);
    switch (x->u) {
    case U_SLEEP:
        if (ev_PANEL_BAD(x))
            TAKE(U01, PANEL_BAD, U_FAILED);
        if (ev_ALERT_VIEW(x))
            TAKE(U02, ALERT_VIEW, U_STATUS);
        if (ev_CALL_VIEW(x))
            TAKE(U03, CALL_VIEW, U_LIVE);
        if (ev_WAKE(x))
            TAKE(U04, WAKE, U_HOME);
        break;
    case U_HOME:
        if (ev_PANEL_BAD(x))
            TAKE(U05, PANEL_BAD, U_FAILED);
        if (ev_ALERT_VIEW(x))
            TAKE(U06, ALERT_VIEW, U_STATUS);
        if (ev_CALL_VIEW(x))
            TAKE(U07, CALL_VIEW, U_LIVE);
        if (ev_DETAILS(x))
            TAKE(U08, DETAILS, U_STATUS);
        if (ev_UI_DUE(x))
            TAKE(U09, UI_DUE, U_SLEEP);
        break;
    case U_LIVE:
        if (ev_PANEL_BAD(x))
            TAKE(U10, PANEL_BAD, U_FAILED);
        if (ev_VIEW_CLOSED(x))
            TAKE(U11, VIEW_CLOSED, U_HOME);
        if (ev_UI_COMMAND(x))
            TAKE(U12, UI_COMMAND, U_LIVE);
        break;
    case U_STATUS:
        if (ev_PANEL_BAD(x))
            TAKE(U13, PANEL_BAD, U_FAILED);
        if (ev_CALL_VIEW(x))
            TAKE(U14, CALL_VIEW, U_LIVE);
        if (ev_BACK(x))
            TAKE(U15, BACK, U_HOME);
        if (ev_ACK_KEY(x))
            TAKE(U16, ACK_KEY, U_STATUS);
        break;
    case U_FAILED:
        if (ev_PANEL_RESET(x))
            TAKE(U17, PANEL_RESET, U_HOME);
        break;
    default: TAKE(G1, KERNEL_BAD, U_SLEEP);
    }
    TAKE(HOLD, OTHERWISE, x->u);
}

static struct choice select_F(const struct scan *x)
{
    if (ev_RESET(x))
        TAKE(G0, RESET, F_CLEAR);
    if (ev_KERNEL_BAD(x))
        TAKE(G1, KERNEL_BAD, F_CLEAR);
    switch (x->f) {
    case F_CLEAR:
        if (ev_ASSERT(x))
            TAKE(F01, ASSERT, F_ACTIVE);
        if (ev_RESTORE(x))
            TAKE(F02, RESTORE, F_LATCHED);
        break;
    case F_ACTIVE:
        if (ev_CAUSE_GONE(x) && (x->manual_clear))
            TAKE(F03, CAUSE_GONE, F_LATCHED);
        if (ev_CAUSE_GONE(x) && (!x->manual_clear))
            TAKE(F04, CAUSE_GONE, F_CLEAR);
        if (ev_ACK(x))
            TAKE(F05, ACK, F_ACKED);
        break;
    case F_ACKED:
        if (ev_CAUSE_GONE(x) && (x->manual_clear))
            TAKE(F06, CAUSE_GONE, F_LATCHED);
        if (ev_CAUSE_GONE(x) && (!x->manual_clear))
            TAKE(F07, CAUSE_GONE, F_CLEAR);
        if (ev_ESCALATE(x))
            TAKE(F08, ESCALATE, F_ACTIVE);
        break;
    case F_LATCHED:
        if (ev_ASSERT(x))
            TAKE(F09, ASSERT, F_ACTIVE);
        if (ev_CLEAR_KEY(x))
            TAKE(F10, CLEAR_KEY, F_CLEAR);
        break;
    default: TAKE(G1, KERNEL_BAD, F_CLEAR);
    }
    TAKE(HOLD, OTHERWISE, x->f);
}

static struct choice select_M(const struct scan *x)
{
    if (ev_RESET(x))
        TAKE(G0, RESET, M_IDLE);
    if (ev_KERNEL_BAD(x))
        TAKE(G1, KERNEL_BAD, M_IDLE);
    if (ev_SERVICE_CLOSED(x))
        TAKE(G5, SERVICE_CLOSED, M_IDLE);
    switch (x->m) {
    case M_IDLE:
        if (ev_SERVICE_OPEN(x))
            TAKE(M01, SERVICE_OPEN, M_MENU);
        break;
    case M_MENU:
        if (ev_EDIT(x))
            TAKE(M02, EDIT, M_DRAFT);
        if (ev_UPDATE(x))
            TAKE(M03, UPDATE, M_STAGE);
        if (ev_EXIT_KEY(x))
            TAKE(M04, EXIT_KEY, M_FINISH);
        break;
    case M_DRAFT:
        if (ev_EDIT_BAD(x))
            TAKE(M05, EDIT_BAD, M_MENU);
        if (ev_EDIT_OK(x))
            TAKE(M06, EDIT_OK, M_COMMIT);
        break;
    case M_COMMIT:
        if (ev_WRITE_BAD(x))
            TAKE(M07, WRITE_BAD, M_FINISH);
        if (ev_WRITE_OK(x))
            TAKE(M08, WRITE_OK, M_FINISH);
        break;
    case M_STAGE:
        if (ev_UPDATE_BAD(x))
            TAKE(M09, UPDATE_BAD, M_FINISH);
        if (ev_UPDATE_OK(x))
            TAKE(M10, UPDATE_OK, M_FINISH);
        break;
    case M_FINISH:
        if (ev_EXIT_PENDING(x))
            TAKE(M11, EXIT_PENDING, M_FINISH);
        break;
    default: TAKE(G1, KERNEL_BAD, M_IDLE);
    }
    TAKE(HOLD, OTHERWISE, x->m);
}

/* Inspect all current states before using a state-dependent predicate. */
static bool valid_states(const struct scan *x)
{
    return (x->s >= S_BOOT && x->s <= S_MAINT) &&
           (x->p >= P_SENSE && x->p <= P_CRITICAL) &&
           (x->d >= D_UNKNOWN && x->d <= D_HELD) &&
           (x->l >= L_INHIBIT && x->l <= L_RELEASED) &&
           (x->a >= A_IDLE && x->a <= A_DENIED) &&
           (x->r >= R_OFF && x->r <= R_ISOLATED) &&
           (x->c >= C_IDLE && x->c <= C_ENDING) &&
           (x->v >= V_OFF && x->v <= V_FAILED) &&
           (x->b >= B_MUTED && x->b <= B_FAILED) &&
           (x->n >= N_DOWN && x->n <= N_BACKOFF) &&
           (x->u >= U_SLEEP && x->u <= U_FAILED) &&
           (x->f >= F_CLEAR && x->f <= F_LATCHED) &&
           (x->m >= M_IDLE && x->m <= M_FINISH);
}

/* User commands and callbacks in x were validated for this generation.
 * New critical conditions, permit withdrawal and privacy vetoes must be
 * visible in the snapshot before arbitration, not posted a scan too late. */
static struct plan decide(struct scan x)
{
    struct plan p;
    x.invalid_state = x.invalid_state || !valid_states(&x);
    /* Merge direct sensor vetoes before choosing the supervisor. Remaining
     * masks (e.g. retained incidents) are supplied by the caller. */
    if (ev_P_CRIT(&x) || x.p == P_CRITICAL) x.stop_mask=true;
    if (ev_CONTACT_BAD(&x) || x.hard_trip) x.entry_mask=true;
    p.next[S] = select_S(&x);
    x.s_next = p.next[S].to;
    p.next[P] = select_P(&x);
    p.next[D] = select_D(&x);
    p.next[L] = select_L(&x);
    p.next[A] = select_A(&x);
    p.next[R] = select_R(&x);
    p.next[C] = select_C(&x);
    p.next[V] = select_V(&x);
    p.next[B] = select_B(&x);
    p.next[N] = select_N(&x);
    p.next[U] = select_U(&x);
    p.next[F] = select_F(&x);
    p.next[M] = select_M(&x);
    /* No half-grant. Even this demonstration rejects split decisions. */
    assert((strcmp(p.next[A].id,"A14") == 0) == (strcmp(p.next[L].id,"L07") == 0));
    return p;
}
/* Fixture only. These facts stand in for already-qualified hardware inputs. */
static struct scan idle_fixture(void)
{
    return (struct scan){
        .s=S_NORMAL, .p=P_LINE, .d=D_CLOSED, .l=L_READY, .a=A_IDLE,
        .r=R_READY, .c=C_IDLE, .v=V_OFF, .b=B_MUTED, .n=N_DOWN,
        .u=U_HOME, .f=F_CLEAR, .m=M_IDLE, .now=1000,
        .clock_ok=true, .dispatcher_ok=true, .rail_ok=true, .power_valid=true,
        .power_usable=true, .line_good=true, .contact_valid=true,
        .closed_stable=true, .latch_valid=true, .latch_engaged=true, .off_proven=true,
        .reader_enabled=true, .reader_budget=true, .reader_present=true,
        .local_audio_ok=true, .video_allowed=true, .video_power=true,
        .sink_allowed=true, .audio_allowed=true, .bell_budget_ok=true
    };
}
static struct scan offer_fixture(void)
{
    struct scan x=idle_fixture();
    x.a=A_OFFER;
    x.auth_by=11000;
    x.offer_by=1250;
    x.source_live=x.binding_live=x.policy_epoch_ok=x.policy_current=true;
    x.unused_offer=x.audit_reserved=true;
    return x;
}

static void print_step(const char *when, struct plan plan, enum region who)
{
    printf("%-34s %-4s %s\n", when, plan.next[who].id, plan.next[who].event);
}

/* Example GPIO adapter. The pull-up or pull-down is handled by the board.
 * raw_pressed already means pressed=true. Call once per sample with monotonic ms.
 * Rearm after a qualified release. Threshold here is illustrative only. */
struct bell_filter {
    bool last_raw, stable;
    uint64_t changed_at;
};
static void sample_bell(struct bell_filter *f, struct scan *x, bool raw_pressed)
{
    x->bell_was_down = f->stable;
    if (raw_pressed != f->last_raw) {
        f->last_raw = raw_pressed;
        f->changed_at = x->now;
    }
    if (x->now >= f->changed_at && x->now - f->changed_at >= 30)
        f->stable = f->last_raw;
    x->bell_down = f->stable;
}

/* Teaching example for one fault instance, E11. A real detector runs even
 * when another transition wins. Preserve every independent fault cause. */
static void sample_pickup_fault(struct scan *x)
{
    x->manual_clear = true;
    x->cause_active = (x->l == L_PICKUP && ev_PICK_DUE(x)) ||
                      (x->l == L_RELEASED && ev_DRIVE_LOST(x));
}

static void demo(void)
{
    puts("Selected transitions in simulated snapshots");
    struct scan x=idle_fixture();
    struct bell_filter bell={0};
    x.now=970; sample_bell(&bell,&x,true);
    print_step(" 970 ms  Raw button edge",decide(x),C);
    x.now=1000; sample_bell(&bell,&x,true);
    struct plan p=decide(x);
    print_step("1000 ms  Bell pressed", p, C);
    x.c=p.next[C].to; /* Demo applies just the call transition. */
    x.ring_by=x.now+30000;
    x.now=1010; sample_bell(&bell,&x,true);
    p=decide(x);
    print_step("1010 ms  Held button", p, C);
    print_step("1010 ms  Camera demand", p, V);
    x.now=2000; sample_bell(&bell,&x,false);
    x.local_answer=x.local_session_ok=true;
    p=decide(x);
    print_step("2000 ms  Resident answers", p, C);
    x.c=p.next[C].to;
    x.local_answer=false;
    x.talk_by=x.now+180000;
    x.now=2010;
    print_step("2010 ms  Conversation demand",decide(x),B);

    x=offer_fixture();
    p=decide(x);
    print_step("Independent valid offer",p,A);
    print_step("Same scan, strike decision",p,L);
    x.entry_mask=true;
    p=decide(x);
    print_step("Alternative: tamper with offer",p,A);
    print_step("Same scan, strike inhibited",p,L);
    x=idle_fixture(); x.l=L_PICKUP; x.permit_live=true;
    x.now=1250; x.pick_by=1250; x.pulse_by=4000;
    sample_pickup_fault(&x);
    p=decide(x);
    print_step("No pickup by deadline",p,L);
    print_step("E11 fault instance",p,F);
}
static void expect(struct scan x, enum region r, const char *id)
{
    const char *actual=decide(x).next[r].id;
    if (strcmp(actual,id)) {
        fprintf(stderr,"Expected %s, got %s\n",id,actual);
        exit(EXIT_FAILURE);
    }
}
static void checks(void)
{
    struct scan x=idle_fixture();
    expect(x,C,"HOLD");
    x.bell_down=true; expect(x,C,"C01");
    x.bell_was_down=true; expect(x,C,"HOLD");
    x.c=C_RINGING; x.ring_by=2000; x.n=N_UP;
    x.phone_answer=x.remote_trusted=x.invitation_live=x.phone_audio_ok=true;
    expect(x,C,"C07");
    x.local_answer=x.local_session_ok=true;
    expect(x,C,"C06");
    x.now=2000; expect(x,C,"C05");
    x=idle_fixture(); x.a=A_VERIFY;
    x.source_live=x.binding_live=x.policy_epoch_ok=true;
    x.auth_by=1001; x.proof_result=x.proof_bound=x.proof_valid=true;
    expect(x,A,"A06"); x.more_factors=true; expect(x,A,"A05");
    x.now=1001; expect(x,A,"A03");
    x.binding_live=false; expect(x,A,"G4");

    x=offer_fixture(); expect(x,A,"A14"); expect(x,L,"L07");
    x.now=x.offer_by; expect(x,A,"A13"); expect(x,L,"HOLD");
    x=offer_fixture(); x.entry_mask=true; expect(x,A,"A13"); expect(x,L,"G3");
    x=offer_fixture(); x.stop_mask=true; expect(x,S,"S09"); expect(x,A,"G2"); expect(x,L,"G3");
    x=offer_fixture(); x.raw_open=true; expect(x,A,"A13"); expect(x,L,"L06");
    x=offer_fixture(); x.source_live=false; expect(x,A,"A13");

    x=idle_fixture(); x.l=L_PICKUP; x.permit_live=true;
    x.pick_by=1250; x.pulse_by=4000; x.now=1250;
    expect(x,L,"L09"); x.raw_open=true; expect(x,L,"L08");
    x.closed_stable=false; expect(x,D,"HOLD");
    x.open_stable=true; x.passage_evidence=true; expect(x,D,"D04");
    x.passage_evidence=false; expect(x,D,"D05");
    x=idle_fixture(); x.l=L_RELEASED; x.permit_live=true;
    x.current_in_range=x.keeper_released=x.feedback_valid=true; x.pulse_by=1000;
    expect(x,L,"L12");
    x.l=L_OFF_CHECK; x.off_by=1000; x.off_proven=false; expect(x,L,"L02");

    x=idle_fixture(); x.f=F_ACTIVE; x.cause_active=true;
    x.ack_arrived=x.operator_can_ack=x.incident_matches=true;
    expect(x,F,"F05");
    x.f=F_ACKED; x.cause_active=false; x.manual_clear=true;
    x.recovery_test_ok=true; x.clear_by=1000; expect(x,F,"F06");
    x.f=F_LATCHED; x.clear_request=x.present_local=x.repair_authorized=true;
    expect(x,F,"HOLD"); x.clearance_saved=true; expect(x,F,"F10");
    x.cause_active=true; expect(x,F,"F09");

    x=idle_fixture(); x.r=R_BACKOFF; x.v=V_RETRY; x.c=C_RINGING;
    x.retry_by[R]=1000; x.retry_by[V]=2000;
    expect(x,R,"R10"); expect(x,V,"HOLD");
    x.v=V_STREAM; x.frame_by=1001; expect(x,V,"HOLD");
    x.camera_generation_ok=x.read_succeeded=x.frame_valid=true; expect(x,V,"V07");
    x.now=1001; expect(x,V,"V06");
    x=idle_fixture(); x.n=N_UP; x.network_enabled=x.paired=x.network_power=x.remote_trusted=true;
    x.message_arrived=true; expect(x,N,"N07");
    x.message_valid=x.message_fresh=x.message_scoped=true; expect(x,N,"N08");
    x.missed_beats=3; expect(x,N,"N06");
    x=idle_fixture(); x.s=S_MAINT; x.operator_trusted=true; x.m=M_FINISH;
    expect(x,M,"M11"); x.service_exit_received=true;
    expect(x,S,"S18"); expect(x,M,"G5");
    x=offer_fixture(); x.supply_trip=true;
    expect(x,P,"P05"); expect(x,S,"S09"); expect(x,L,"G3"); expect(x,A,"G2");
    x=idle_fixture(); x.l=L_PICKUP; x.pick_by=1000; x.pulse_by=4000; x.permit_live=true;
    sample_pickup_fault(&x); expect(x,L,"L09"); expect(x,F,"F01");
    x=idle_fixture(); struct bell_filter f={0};
    sample_bell(&f,&x,true); expect(x,C,"HOLD");
    x.now=1010; sample_bell(&f,&x,false);
    x.now=1020; sample_bell(&f,&x,true);
    x.now=1049; sample_bell(&f,&x,true); expect(x,C,"HOLD");
    x.now=1050; sample_bell(&f,&x,true); expect(x,C,"C01");
    x.now=1090; sample_bell(&f,&x,true); expect(x,C,"HOLD");
    x=idle_fixture(); x.c=STATE_END; expect(x,S,"G1");
    x.reset_seen=true; expect(x,L,"G0");
    puts("All example checks passed.");
}

struct entry { const char *name, *text, *uses; unsigned line; };
static const struct entry dictionary[] = {
    {"RESET",
     "At power-on, after a watchdog or brownout reset, or on a deliberate reboot, discard all volatile sessions. A dead CPU cannot dispatch this event. Initialize safe hardware first, then model the new boot with RESET.",
     "G0  ALL -> INITIAL  [Power-on, brownout, watchdog or commanded reboot]  Force OFF and mute. Discard work. Restore retained incidents, retry budgets and quarantines before admission.", 211},
    {"KERNEL_BAD",
     "A state value is illegal, an invariant fails, essential work is lost or execution timing becomes untrustworthy. Stop relying on the scheduler. The example reports the reset decision. An independent supervisor must enforce it.",
     "G1  ALL -> INITIAL  [Illegal state, broken invariant or untrusted dispatcher]  Inhibit independently. Preserve E05 when possible. Force supervised restart.", 221},
    {"RUN_LOST",
     "Either the present or selected next mode is outside NORMAL and LIMITED. Cancel visitor, authorization, reader, network and media work on this scan. The condition stays true through startup or service.",
     "G2  A R C V B N -> INITIAL  [Outside RUN now or leaving it on this commit]  Deny and erase work. Close media gates. Fence, release and stop drivers. Retain quarantines.", 232},
    {"TRIP",
     "A current or retained blocker, unsafe supply, independent trip input or departure from RUN overrides the lock machine. Drop the command even in PICKUP. Keep monitoring actual current after the cut.",
     "G3  L -> INHIBIT  [Outside RUN, leaving RUN, power unsafe, STOP or ENTRY mask]  Force OFF and cancel permit. Keep original drop deadline and independent off monitor.", 242},
    {"CONTEXT_LOST",
     "A request in VERIFY, SECOND or POLICY lost its original session, reader, privileges or policy version. Erase its proof. In OFFER the equivalent check causes REFUSE. A later reconnect must not restore the request.",
     "G4  A -> DENIED  [In VERIFY, SECOND or POLICY and bound context invalidated]  Revoke evidence immediately. Audit rejection with no extension.", 252},
    {"SERVICE_CLOSED",
     "The supervisor is outside maintenance or leaving it now. End the service transaction, fence writes and drop drafts. A newly granted maintenance session starts on the following scan.",
     "G5  M -> IDLE  [Outside MAINT or leaving it on this commit]  Fence writes. Discard drafts. Recover any journal through the loader.", 262},
    {"DISABLE",
     "The approved hardware configuration excludes this adapter or its power allocation was withdrawn. Discard its input. A configured reader that disappears unexpectedly instead produces READER_BAD.",
     "G6  R -> OFF  [Adapter removed by approved policy or disabled by budget]  Stop capture. Destroy evidence and invalidate dependent work.", 272},
    {"BOOT_FAIL",
     "After inspecting slots and boot records, no permitted image remains, or the failed-boot limit was reached. Enter restricted recovery. While verification is pending, leave selection_done false.",
     "S01  S.BOOT -> BLOCKED  [No trusted target or boot loop]  Block normal boot. Set E01.", 282},
    {"TRIAL_BAD",
     "Before launching a trial image, the loader rejects it or sees an unconfirmed earlier attempt. A verified fallback exists. Select it once, update the boot record and restart selection. Clear the rejected-trial result after handling.",
     "S02  S.BOOT -> BOOT  [Valid fallback remains]  Set E21. Select trusted fallback once.", 292},
    {"IMAGE_OK",
     "The selected image and boot metadata pass verification. Begin the mandatory checks. This establishes permission to execute the image, not permission to operate the strike.",
     "S03  S.BOOT -> TEST  [Selected image trusted]  Start supervised self-test deadline.", 301},
    {"TRIAL_FAIL",
     "An unconfirmed candidate fails a mandatory test or fails to finish before the trial deadline. Record the failed attempt and return to the loader. This row precedes ordinary TEST_FAIL.",
     "S04  S.TEST -> BOOT  [Unconfirmed trial fails or expires]  Record E21. Restart through loader.", 311},
    {"TEST_FAIL",
     "A mandatory RAM, configuration, supply or control-I/O test fails, or the self-test deadline arrives. A missing optional camera is normally a warning instead. During a trial the earlier TRIAL_FAIL row wins.",
     "S05  S.TEST -> BLOCKED  [Mandatory test failed or timed out]  Record failed checks. Raise E02.", 321},
    {"TEST_DONE",
     "All mandatory checks finished before timeout, including restoration of retained fault masks. A remaining STOP sends the system to BLOCKED. An entry restriction or optional warning gives LIMITED. Otherwise select NORMAL.",
     "S06  S.TEST -> BLOCKED  [STOP or retained stop present]  Show active blockers. Do not arm." "\n"
     "S07  S.TEST -> LIMITED  [Core passed and WARN]  Confirm healthy image. Mask lost features." "\n"
     "S08  S.TEST -> NORMAL  [Core passed and no WARN]  Confirm healthy image. Enable policy.", 331},
    {"STOP_SET",
     "Any unresolved system-wide blocker is present while running. For example, a critical supply failure can end all sessions in the same scan. Include newly sampled as well as remembered causes in this flag.",
     "S09  S.NORMAL -> BLOCKED  [Any system blocker]  Revoke sessions. Trip application output." "\n"
     "S12  S.LIMITED -> BLOCKED  [Any system blocker]  Revoke sessions. Trip application output.", 341},
    {"ADMIN_ENTER",
     "The local operator requests maintenance and passes role, physical presence, power and idle checks. The door must be proven secure. A competing STOP has higher priority.",
     "S10  S.NORMAL -> MAINT  [Service gate passes]  Acquire exclusive service mode." "\n"
     "S13  S.LIMITED -> MAINT  [Service gate passes]  Acquire exclusive service mode.", 350},
    {"WARN_SET",
     "At least one feature is impaired or application entry is inhibited. NORMAL becomes LIMITED. A failed camera can leave an audio call working. A simultaneous STOP overrides this row.",
     "S11  S.NORMAL -> LIMITED  [Any optional loss]  Advertise reduced capabilities.", 360},
    {"WARN_CLEAR",
     "All restrictions have cleared after the required tests or stable dwell. Restore available capabilities. Never resume an old call, authorization or unlock command automatically.",
     "S14  S.LIMITED -> NORMAL  [All warnings recovered]  Recompute capabilities. Do not resume calls.", 369},
    {"REPAIR_ENTER",
     "A physically present authorized technician requests restricted repair from BLOCKED. This example requires physical strike isolation before recovery work and a trusted recovery environment.",
     "S15  S.BLOCKED -> MAINT  [Trusted recovery gate passes]  Permit restricted repair only.", 379},
    {"RETEST",
     "The last system blocker has cleared and recovery checks permit another boot. Run the verified startup path again. A stored manual fault must be cleared separately. Simply pressing ACK cannot satisfy this condition.",
     "S16  S.BLOCKED -> BOOT  [All STOP causes cleared]  Restart through verified loader.", 390},
    {"SERVICE_ABORT",
     "A new unsafe condition, lost operator trust or a write that cannot be isolated interrupts service. Abort takes priority over normal exit. Preserve the last known valid record and investigate before continuing.",
     "S17  S.MAINT -> BLOCKED  [Unsafe condition or lost control]  Cancel uncommitted work. Keep recovery record.", 400},
    {"SERVICE_EXIT",
     "The supervisor received the FINISH request, the operator cancelled or service timed out. Return through verified boot. A request to exit does not prove that a staged update succeeded.",
     "S18  S.MAINT -> BOOT  [Done, idle timeout or cancel]  Reboot and validate installed state.", 410},
    {"P_CRIT",
     "A hardware trip, unusable supply or invalid critical measurement makes operation unsafe. Initial sensing gets a bounded qualification interval with the strike inhibited. Once qualified, losing a critical reading trips immediately.",
     "P01  P.SENSE -> CRITICAL  [Unsafe or test expired]  Isolate loads. Assert E03." "\n"
     "P05  P.LINE -> CRITICAL  [Unsafe, hot or invalid reading]  Trip immediately. Save if safe." "\n"
     "P08  P.BATTERY -> CRITICAL  [Unsafe, hot or invalid reading]  Trip immediately. Save if safe." "\n"
     "P11  P.LOW -> CRITICAL  [Unsafe, hot or invalid reading]  Trip immediately. Save if safe.", 420},
    {"P_LOW",
     "Mains is unavailable and qualified backup power is usable but below the low-reserve threshold. Shed video and network demand. Check the rail separately before allowing any strike command.",
     "P02  P.SENSE -> LOW  [Backup low but operation valid]  Shed video and network. Raise E04." "\n"
     "P06  P.LINE -> LOW  [Usable low reserve]  Shed video and network. Raise E04." "\n"
     "P09  P.BATTERY -> LOW  [Usable low reserve]  Shed video and network. Raise E04.", 431},
    {"P_BAT",
     "The mains source is unavailable but the qualified battery can support normal backup operation. Use a load-qualified measurement with hysteresis so small voltage changes do not toggle states.",
     "P03  P.SENSE -> BATTERY  [Backup qualified]  Show backup operation." "\n"
     "P07  P.LINE -> BATTERY  [Healthy backup, mains lost]  Recompute operating budget." "\n"
     "P12  P.LOW -> BATTERY  [Healthy backup, mains lost]  Recompute operating budget.", 441},
    {"P_LINE",
     "Mains and required rails are stable within the board limits. If mains returns while the machine is in CRITICAL, first satisfy P_STABLE and requalify in SENSE.",
     "P04  P.SENSE -> LINE  [Mains and rails qualified]  Announce normal source." "\n"
     "P10  P.BATTERY -> LINE  [Stable line and rails]  Clear backup indication." "\n"
     "P13  P.LOW -> LINE  [Stable line and rails]  Clear backup indication.", 450},
    {"P_STABLE",
     "The supply remained continuously healthy for the recovery dwell, nominally 5 s. On any new bad reading cancel the dwell and start again only after health returns. SENSE reclassifies the source.",
     "P14  P.CRITICAL -> SENSE  [Safe for recovery interval]  Restart supply qualification.", 460},
    {"LEAF_CLOSED",
     "The door leaf, meaning the swinging panel, has stayed closed for the debounce interval. A typical example is 30 ms. This starts latch verification. The door may still be physically unsecured.",
     "D01  D.UNKNOWN -> CLOSED  [Qualified contact]  Start closure verification." "\n"
     "D07  D.PASSAGE -> CLOSED  [Qualified contact]  Stop open timer. Check latch." "\n"
     "D10  D.UNEXPLAINED -> CLOSED  [Qualified contact]  Stop open timer. Check latch." "\n"
     "D13  D.HELD -> CLOSED  [Qualified contact]  End held condition. Verify latch.", 470},
    {"LEAF_OPEN",
     "An open signal survives debounce. From CLOSED, use the one-time evidence captured on the raw opening to classify a permitted passage. Unknown history or missing evidence means an unexplained opening. The raw edge can cut drive earlier.",
     "D02  D.UNKNOWN -> UNEXPLAINED  [Qualified, no reliable history]  Record unverified opening. Raise E08." "\n"
     "D04  D.CLOSED -> PASSAGE  [Valid passage evidence]  Consume evidence. Start held timer." "\n"
     "D05  D.CLOSED -> UNEXPLAINED  [No valid evidence]  Start held timer. Raise E08.", 480},
    {"CONTACT_BAD",
     "The contact wiring is open, shorted, contradictory or stale. Mark position unknown and inhibit release through E07. During normal debounce both stable flags can briefly be false without a circuit fault.",
     "D03  D.CLOSED -> UNKNOWN  [Open circuit, short or stale]  Invalidate position. Assert E07." "\n"
     "D06  D.PASSAGE -> UNKNOWN  [Supervision lost]  Invalidate position. Assert E07." "\n"
     "D09  D.UNEXPLAINED -> UNKNOWN  [Supervision lost]  Invalidate position. Assert E07." "\n"
     "D12  D.HELD -> UNKNOWN  [Supervision lost]  Invalidate position. Assert E07.", 490},
    {"HELD_DUE",
     "The leaf remains open at the original held-open deadline, nominally 30 s after qualified opening. Do not restart this timer for repeated samples. A qualifying closure has higher priority.",
     "D08  D.PASSAGE -> HELD  [Still open at deadline]  Escalate duration alarm E09." "\n"
     "D11  D.UNEXPLAINED -> HELD  [Still open at deadline]  Escalate duration alarm E09.", 500},
    {"DRIVE_SAFE",
     "The controller is in RUN, supply and protection checks are ready and all relevant trips have cleared. This only begins OFF verification. It never turns the strike on.",
     "L01  L.INHIBIT -> OFF_CHECK  [RUN and all trips clear]  Verify OFF without extending Toff.", 509},
    {"OFF_DUE",
     "The off-current deadline arrives without prior timely proof that current fell. A late sample must not erase a missed deadline. Keep this monitor running even if another rule has already forced INHIBIT. Raise E10.",
     "L02  L.OFF_CHECK -> INHIBIT  [OFF not proven by deadline]  Trip independent cutoff. Assert E10.", 519},
    {"OFF_OK",
     "Measured current fell into the OFF range before the allowed decay deadline and remains valid. Capture the timely proof with the falling-edge generation. A GPIO reading alone cannot establish this.",
     "L03  L.OFF_CHECK -> WAIT_SECURE  [Measured off and stable]  Start or continue latch supervision.", 529},
    {"SECURE_DUE",
     "The leaf is qualified closed, release has ended, and latch engagement was not confirmed within the close allowance. Report E12 even if a late sample subsequently looks good. An open leaf uses the held-open timer instead.",
     "L04  L.WAIT_SECURE -> INHIBIT  [Closed, no latch confirmation]  Set E12. Require inspection.", 539},
    {"SECURE_OK",
     "Closed contact, valid engaged latch and measured OFF agree. The cooldown has elapsed or no earlier pulse requires it. READY permits a new decision only. It does not grant entry.",
     "L05  L.WAIT_SECURE -> READY  [Secure and cooldown over]  Enable fresh arbitration.", 548},
    {"SECURE_LOST",
     "While READY, a raw opening, lost latch indication, stale feedback or absent OFF proof immediately withdraws readiness. The filtered contact event may come later. A trip overrides this local route.",
     "L06  L.READY -> WAIT_SECURE  [Leaf or latch no longer secure]  Disarm. Supervise passage or relatch.", 558},
    {"PULSE_START",
     "On the first scan with an offer, recheck every permission and physical input. Both A14 and L07 must be selected together. The real controller would spend the offer before a bounded command. No driver, button or network packet may post this decision directly.",
     "L07  L.READY -> PICKUP  [Commit gate passes]  Consume grant. Start one-shot and pickup." "\n"
     "A14  A.OFFER -> IDLE  [Commit gate passes]  Mark spent with L. Report command only.", 568},
    {"CUT",
     "During PICKUP or RELEASED, stop drive on a raw opening, cancellation, revoked permit or original pulse deadline. Capture valid passage evidence at the raw edge. A later command must never extend the deadline.",
     "L08  L.PICKUP -> OFF_CHECK  [Open edge, cancellation or end]  Remove drive. Start OFF check." "\n"
     "L12  L.RELEASED -> OFF_CHECK  [Open edge, cancellation or end]  Remove drive. Verify drop-out.", 582},
    {"PICK_DUE",
     "The requested current and mechanical release were not both confirmed before the pickup limit, nominally 250 ms after PULSE_START. Stop drive and raise E11. Do not retry automatically.",
     "L09  L.PICKUP -> INHIBIT  [Release not proven in time]  Remove drive. Set E11.", 592},
    {"PICK_OK",
     "Current and the strike keeper, the movable retaining part, both confirm release within the pickup interval. Record the proof and keep the original pulse end time. The door can still be closed.",
     "L10  L.PICKUP -> RELEASED  [Current and release proven]  Report release. Preserve original deadline.", 602},
    {"DRIVE_LOST",
     "After pickup was confirmed, a required measurement goes invalid or indicates an unexpected loss of drive while still commanded ON. Samples belong to the current pulse. Normal decay after a commanded cut belongs to OFF_CHECK.",
     "L11  L.RELEASED -> INHIBIT  [Unexpected feedback loss]  Drop output. Set E11.", 612},
    {"REQUEST",
     "A fresh, correctly addressed first credential or explicit indoor or permitted phone command arrives. Deliver one candidate to IDLE. The admission guard can still reject a barred or busy source. An answer action is never a release request.",
     "A01  A.IDLE -> IDLE  [Not ready, barred or rate limited]  Deny generically. Audit reason." "\n"
     "A02  A.IDLE -> VERIFY  [Admissible and capacity free]  Bind source, session, nonce and expiry.", 622},
    {"AUTH_DUE",
     "The total request window has expired in VERIFY, SECOND or POLICY. Start the timer once on A02, nominally for 10 s. Asking for another factor does not extend it. OFFER checks the same deadline during arbitration.",
     "A03  A.VERIFY -> DENIED  [Deadline reached]  Erase evidence. Count timeout." "\n"
     "A07  A.SECOND -> DENIED  [Deadline reached]  Cancel transaction." "\n"
     "A10  A.POLICY -> DENIED  [Deadline reached]  Expire request.", 632},
    {"PROOF_BAD",
     "The verifier completes for this request and reports failed evidence. A callback with the wrong transaction ID is discarded before this test. The controller records a failure without revealing sensitive details outside.",
     "A04  A.VERIFY -> DENIED  [No match or invalid evidence]  Update persistent failure budget.", 642},
    {"PROOF_OK",
     "This factor is valid for the pending transaction. If policy still requires a distinct second factor, ask for it. Otherwise move to policy evaluation. Successful identification alone cannot release the strike.",
     "A05  A.VERIFY -> SECOND  [Another factor required]  Bind principal. Prompt for next factor." "\n"
     "A06  A.VERIFY -> POLICY  [Factors complete]  Request current policy evaluation.", 652},
    {"NEXT_PROOF",
     "Another credential arrives during SECOND for the live transaction. Compare principal and method with the expected independent factor. A mismatch is denied. A match returns to VERIFY so the second proof itself is checked.",
     "A08  A.SECOND -> DENIED  [Wrong factor or subject]  Count failure. Erase pending data." "\n"
     "A09  A.SECOND -> VERIFY  [Expected method and subject]  Verify new proof under same request ID.", 662},
    {"POLICY_NO",
     "The current policy evaluation returned deny or indeterminate. Reasons can include revocation, the wrong door, an invalid schedule or a missing factor. Failure to return any decision eventually hits AUTH_DUE.",
     "A11  A.POLICY -> DENIED  [Denied or indeterminate]  Record generic rejection.", 672},
    {"POLICY_YES",
     "The live evaluation explicitly approves all required factors, role, door and time conditions. Create a short one-use offer. Check its current validity again in the next scan.",
     "A12  A.POLICY -> OFFER  [Fresh and fully authorized]  Reserve one-use offer with short expiry.", 681},
    {"REFUSE",
     "An offer exists but at least one final check fails. Examples include expiry, a door edge, lost network trust or a failed audit reservation. Destroy the offer immediately. G2 takes precedence if leaving RUN.",
     "A13  A.OFFER -> DENIED  [Any gate fails or offer expires]  Destroy offer. Audit refusal.", 691},
    {"NOTICE_DUE",
     "The generic failure message has been visible for its allotted time, nominally 1 s. Return to IDLE. Retain rate limits and audit history after the display clears.",
     "A15  A.DENIED -> IDLE  [Generic notice finished]  Clear transient UI result.", 700},
    {"ENABLE",
     "The installed reader is configured, power is available and no quarantine remains. Open a fresh driver generation and start probing. Apply this per RFID, keypad or fingerprint instance.",
     "R01  R.OFF -> PROBE  [Configured, allowed, not quarantined]  Create driver generation. Probe device.", 710},
    {"PROBE_FAIL",
     "Identity, protocol, capability or self-test failed, or no result arrived before the probe deadline, nominally 2 s. Count the failure against this reader and schedule backoff.",
     "R02  R.PROBE -> BACKOFF  [Failure or timeout]  Invalidate generation. Count fault E13.", 719},
    {"PROBE_OK",
     "The expected reader responded correctly before timeout. Wait for a neutral input before arming it so an already held card or finger does not start another request.",
     "R03  R.PROBE -> READY  [All tests pass]  Require neutral input before arming.", 728},
    {"READER_BAD",
     "An expected module disappears, fails I/O, misses three heartbeats or stalls while capturing input. Invalidate this reader’s unfinished evidence and retry within budget. This is different from a user presenting poor evidence.",
     "R04  R.READY -> BACKOFF  [Missing or unhealthy]  Cancel evidence. Raise E13." "\n"
     "R06  R.CAPTURE -> BACKOFF  [Driver loss or timeout]  Erase scratch. Count E13.", 738},
    {"PRESENT",
     "A card enters the field, a finger touches the sensor or PIN input begins after a neutral interval. Begin capture only once for this presentation. Rearm after release.",
     "R05  R.READY -> CAPTURE  [Fresh edge and armed]  Start bounded evidence acquisition.", 748},
    {"INPUT_BAD",
     "Capture finished, but the sample is malformed, incomplete in format or below the quality threshold. Clear it and prompt for a fresh attempt. A well-formed credential can still fail later in VERIFY.",
     "R07  R.CAPTURE -> READY  [Invalid format or poor sample]  Erase scratch. Apply input rate limit.", 758},
    {"SAMPLE_OK",
     "A complete, current sample is available. Pass it to REQUEST for an idle transaction or NEXT_PROOF for an expected second factor. A usable sample says nothing yet about the owner’s access rights.",
     "R08  R.CAPTURE -> READY  [Fresh, complete evidence]  Offer REQUEST or NEXT_PROOF. Clear buffer.", 768},
    {"RETRY_DUE",
     "This reader, camera, codec or connection has reached its own retry time. R, V and B check their separate retry budgets. N starts a new handshake if still enabled. A camera timer must never wake a reader.",
     "R09  R.BACKOFF -> ISOLATED  [Budget exhausted]  Flag service required." "\n"
     "R10  R.BACKOFF -> PROBE  [Budget remains]  Start another probe." "\n"
     "V12  V.RETRY -> FAILED  [Retry limit reached]  Mark unavailable." "\n"
     "V13  V.RETRY -> START  [Budget remains]  Start fresh generation." "\n"
     "B08  B.RECOVER -> FAILED  [Retry limit reached]  Report ROUTE_LOST. Isolate codec." "\n"
     "B09  B.RECOVER -> START  [Budget remains]  Restart in mute." "\n"
     "N10  N.BACKOFF -> CONNECT  [Enabled and allowed]  Start a fresh handshake.", 778},
    {"READER_RESET",
     "After isolation, a technician confirms repair and authorizes a new probe. Clear this quarantine and retry counter only as part of the tested reset. A card presentation cannot clear it.",
     "R11  R.ISOLATED -> PROBE  [Authorized repair and new probe allowed]  Reset retry budget. Reprobe.", 788},
    {"BELL",
     "A released button becomes stably pressed, nominally after 30 ms. The adapter supplies the current and previous debounced values. Holding the button creates no new edge. A repeat during ringing or conversation never extends the session.",
     "C01  C.IDLE -> RINGING  [Fresh edge within rate budget]  Allocate call ID. Start chime and ring timer." "\n"
     "C04  C.VIEW -> RINGING  [Fresh admissible edge]  Create visitor session. Start ring timer." "\n"
     "C08  C.RINGING -> RINGING  [Repeated edge]  Coalesce without extending timer." "\n"
     "C11  C.LOCAL -> LOCAL  [New press while busy]  Report busy without extending call." "\n"
     "C14  C.PHONE -> PHONE  [New press while busy]  Report busy without extending call.", 798},
    {"PREVIEW",
     "The resident asks to see the outdoor camera while idle, and local viewing is allowed. Start a bounded local preview with no conversation microphone or phone stream.",
     "C02  C.IDLE -> VIEW  [Indoor request and video allowed]  Start local view with timeout.", 807},
    {"VIEW_END",
     "The viewer cancels, the camera becomes unavailable, permission is withdrawn or the preview expires, nominally after 60 s. Remove demand and clear the visible image.",
     "C03  C.VIEW -> IDLE  [Cancel, video unavailable or expiry]  Withdraw view demand.", 816},
    {"CALL_END",
     "While ringing, cancellation, global decline or ring timeout ends the invitation. During a call, hangup, revocation or talk timeout ends the route. At the exact ring deadline a simultaneous answer loses. A phone-only decline need not end the local invitation.",
     "C05  C.RINGING -> ENDING  [Cancel, global decline or ring expiry]  Withdraw all invitations." "\n"
     "C09  C.LOCAL -> ENDING  [Hangup, revocation or talk expiry]  Mute immediately. Revoke session offers." "\n"
     "C12  C.PHONE -> ENDING  [Hangup, revocation or talk expiry]  Mute immediately. Revoke session offers.", 826},
    {"ANSWER_LOCAL",
     "The indoor user accepts this exact ringing session and an indoor audio route is available. Cancel the phone invitation. Local acceptance wins a simultaneous valid phone answer because C06 precedes C07.",
     "C06  C.RINGING -> LOCAL  [Indoor endpoint eligible]  Claim local route. Cancel phone invite.", 837},
    {"ANSWER_PHONE",
     "The paired phone accepts the current invitation over a still-trusted link. Check the call ID and expiry. A delayed answer for an earlier visitor cannot claim the route.",
     "C07  C.RINGING -> PHONE  [Live, authenticated invitee]  Claim phone route. Stop indoor chime.", 846},
    {"ROUTE_LOST",
     "The active conversation endpoint is no longer usable, or codec recovery is exhausted. Immediately stop routing and end the affected call. A remote disconnect alone does not end an indoor conversation.",
     "C10  C.LOCAL -> ENDING  [Endpoint unavailable or audio failed]  Mute both paths. Report interruption." "\n"
     "C13  C.PHONE -> ENDING  [Endpoint unavailable or audio failed]  Mute both paths. Report interruption.", 857},
    {"DRAIN_DUE",
     "ENDING has reached its cleanup bound, nominally 1 s. Keep outputs muted and quarantine resources that have not safely drained. If isolation is unproven, escalate instead of reusing their buffers.",
     "C15  C.ENDING -> IDLE  [Cleanup exceeded bound]  Quarantine stuck drivers. Raise E19.", 868},
    {"DRAIN_OK",
     "Before the deadline, every participating stream is isolated and no old buffer is in use. Retire the session ID. A late callback for this visitor is discarded.",
     "C16  C.ENDING -> IDLE  [Streams isolated and buffers safe]  Retire ID. Return UI to idle.", 877},
    {"VIDEO_ON",
     "A permitted local preview, ringing session, local call or video-enabled phone call needs a camera. The allowed sink and power budget must be available. In OFF request one camera start for this generation.",
     "V01  V.OFF -> START  [Allowed demand, no quarantine]  Start selected driver. Arm startup timer.", 887},
    {"VIDEO_OFF",
     "The final permitted viewer disappeared, privacy or power withdrew permission, or the camera was isolated. Blank the sinks immediately. While running, drain the current borrow before stopping the driver.",
     "V02  V.START -> STOP  [Demand withdrawn]  Cancel startup and fence driver." "\n"
     "V05  V.STREAM -> STOP  [Demand withdrawn]  Blank sinks. Fence work." "\n"
     "V11  V.RETRY -> OFF  [Demand withdrawn]  Retain fault history.", 897},
    {"VIDEO_BAD",
     "Startup failed or took too long, read returned an error, a frame was invalid or no valid frame arrived by the gap deadline. NO_FRAME alone is temporary absence. It does not restart the frame timer.",
     "V03  V.START -> STOP  [Start failed or expired]  Set retry flag and E15." "\n"
     "V06  V.STREAM -> STOP  [Stall, bad frame or read error]  Blank sinks. Set retry flag and E15.", 907},
    {"VIDEO_READY",
     "The selected camera generation initialized before the startup deadline. Enter STREAM and arm the first-frame deadline. Starting the camera and receiving its first image are separate steps.",
     "V04  V.START -> STREAM  [Initialized]  Arm first-frame deadline.", 918},
    {"FRAME",
     "A successful read produced a valid current frame. Deliver only to allowed sinks and pair the successful read with exactly one release, even if discarded. A successful frame is a self-loop that refreshes the gap timer.",
     "V07  V.STREAM -> STREAM  [Valid current generation]  Deliver to allowed sinks. Release once.", 928},
    {"VIDEO_STUCK",
     "STOP reaches its deadline before the driver and all consumers have finished. Fence hardware access and isolate the camera. Do not reuse memory while hardware might still be writing to it.",
     "V08  V.STOP -> FAILED  [Drain deadline reached]  Fence DMA. Quarantine until repair. Set E19.", 939},
    {"VIDEO_STOPPED",
     "The started camera is stopped, all borrowed frames released and the old generation isolated. Return to OFF on normal shutdown. Enter RETRY only if a retry was requested and demand still exists.",
     "V09  V.STOP -> OFF  [Normal stop or no demand]  Retire generation." "\n"
     "V10  V.STOP -> RETRY  [Retry requested and wanted]  Count failed attempt.", 949},
    {"VIDEO_RESET",
     "A service test confirms isolation and camera health after a terminal failure. Clear the quarantine and go to OFF. Only a later valid video demand can start it again.",
     "V14  V.FAILED -> OFF  [Authorized and isolation confirmed]  Reset driver and retry budget.", 959},
    {"AUDIO_ON",
     "The resident or phone answered and the selected pair of endpoints is authorized. Open the codec in mute. Ringing and local preview do not activate conversational microphones.",
     "B01  B.MUTED -> START  [Authorized route, no quarantine]  Select exactly one route. Start muted.", 969},
    {"AUDIO_OFF",
     "The call ended, consent was revoked, the endpoint changed or the route became unsafe. Mute first, then drain old samples. Never send audio collected for the old session into the new one.",
     "B02  B.START -> DRAIN  [Route withdrawn or changed]  Gate capture and playback off." "\n"
     "B05  B.TALK -> DRAIN  [Route withdrawn or changed]  Assert mute before clearing queues." "\n"
     "B07  B.RECOVER -> DRAIN  [Demand withdrawn]  Drain current generation.", 979},
    {"AUDIO_BAD",
     "Codec initialization failed, the startup deadline expired, a required stream stopped advancing or the rolling error budget was reached. Mute and attempt bounded recovery on the same route.",
     "B03  B.START -> RECOVER  [Init failed or startup expired]  Mute. Count fault E16." "\n"
     "B06  B.TALK -> RECOVER  [Stalled or recurring audio errors]  Mute. Count fault E16.", 989},
    {"AUDIO_READY",
     "The correct generation has working capture and playback in both directions. Unmute only the selected indoor or phone route. AUDIO_OFF and AUDIO_BAD take priority on the same scan.",
     "B04  B.START -> TALK  [Both paths stable and permitted]  Unmute only selected pair.", 999},
    {"AUDIO_STUCK",
     "The audio driver did not complete its stop and buffer fencing in time. Keep the hardware muted and quarantine it. Failure to isolate hardware also requires a system-level fault.",
     "B10  B.DRAIN -> FAILED  [Drain deadline reached]  Quarantine. Set E19.", 1009},
    {"AUDIO_STOPPED",
     "All sample queues are empty, hardware has stopped and the previous route can no longer produce data. Retire it and remain MUTED until a new authorized route exists.",
     "B11  B.DRAIN -> MUTED  [Stopped and fenced]  Retire route generation.", 1018},
    {"AUDIO_RESET",
     "A service test verifies the isolated codec is healthy in both directions. A technician authorizes a reset. Return to MUTED without reopening a conversation.",
     "B12  B.FAILED -> MUTED  [Authorized and isolation confirmed]  Reinitialize codec and counters.", 1028},
    {"NET_ENABLE",
     "Phone service is enabled, a valid pairing exists and the power profile permits networking. Begin an authenticated handshake. This event alone gives no remote privileges.",
     "N01  N.DOWN -> CONNECT  [Paired, configured and power allows]  Create connection generation.", 1037},
    {"NET_DISABLE",
     "Pairing, operator configuration or power policy disables networking. Close any connection, cancel remote work and suppress retries until the capability returns.",
     "N02  N.CONNECT -> DOWN  [Disabled or power shed]  Discard connection." "\n"
     "N05  N.UP -> DOWN  [Disabled or power shed]  Revoke remote route and offers." "\n"
     "N09  N.BACKOFF -> DOWN  [No longer enabled]  Clear transient transport.", 1046},
    {"NET_FAIL",
     "A connection attempt fails or times out, an established link loses trust, transport fails or three heartbeats are missed. Revoke dependent phone offers in this same scan. Retry only with a fresh handshake.",
     "N03  N.CONNECT -> BACKOFF  [Failure or deadline]  Close transport. Start backoff E17." "\n"
     "N06  N.UP -> BACKOFF  [Link, trust or heartbeat lost]  Revoke remote route. Start E17.", 1056},
    {"NET_OK",
     "The authenticated connection is bound to the intended device and peer before timeout. Start heartbeat supervision and fresh message sequencing. Merely joining Wi-Fi cannot generate this event.",
     "N04  N.CONNECT -> UP  [Authenticated and fresh]  Start heartbeat and replay tracking.", 1067},
    {"BAD_MESSAGE",
     "An incoming command fails authenticity, sequence, freshness, session binding or scope checks. Drop and rate-limit it. A bad message does not automatically mean the network link is down.",
     "N07  N.UP -> UP  [Invalid, duplicate or expired]  Drop and rate-limit. Record E14.", 1078},
    {"PHONE_MSG",
     "One valid message arrived for this session. Decode an allowed answer, hangup or separately authorized request and pass it to its owner. No incoming message can assert PULSE_START.",
     "N08  N.UP -> UP  [Valid for current session]  Emit typed answer, hangup or request.", 1087},
    {"PANEL_BAD",
     "A display diagnostic fails, an input sticks or an awake panel misses its progress deadline. Invalidate UI commands and use the independent indicator. Do not mistake a deliberately sleeping display for a failed one.",
     "U01  U.SLEEP -> FAILED  [Display or input fault]  Disable touch grants. Raise E18." "\n"
     "U05  U.HOME -> FAILED  [Display or input fault]  Disable touch grants. Raise E18." "\n"
     "U10  U.LIVE -> FAILED  [Display or input fault]  Revoke UI requests. Set E18." "\n"
     "U13  U.STATUS -> FAILED  [Display or input fault]  Disable touch grants. Raise E18.", 1098},
    {"ALERT_VIEW",
     "An alarm requires local attention or the supervisor is entering BLOCKED. Wake the display or open diagnostics. In a live view the persistent banner remains visible without changing the video route.",
     "U02  U.SLEEP -> STATUS  [Alarm or system attention]  Wake on diagnostics." "\n"
     "U06  U.HOME -> STATUS  [Alarm or system attention]  Show diagnostics.", 1108},
    {"CALL_VIEW",
     "A live preview, invitation or conversation needs the session screen. A blocking alert can retain the diagnostics page. The state of the display never authorizes a release.",
     "U03  U.SLEEP -> LIVE  [Call or preview active]  Show current session." "\n"
     "U07  U.HOME -> LIVE  [Call or preview active]  Bind controls to session." "\n"
     "U14  U.STATUS -> LIVE  [Active call and no blocking alert]  Show call with alarm banner.", 1117},
    {"WAKE",
     "A fresh debounced indoor tap or key wakes the idle panel. Consume the waking input. Require release before a new press can operate a displayed control.",
     "U04  U.SLEEP -> HOME  [Debounced touch or key]  Open home and arm idle timer.", 1126},
    {"DETAILS",
     "The resident selects the status page from HOME. Show supply, charge, connected modules, door evidence and incidents. This does not grant permission to edit settings.",
     "U08  U.HOME -> STATUS  [Indoor user requests status]  Open detailed health view.", 1135},
    {"UI_DUE",
     "No accepted user activity occurred before the inactivity deadline, nominally 30 s. Dim the home screen. An incoming alarm or active call has higher priority.",
     "U09  U.HOME -> SLEEP  [No activity]  Dim display.", 1144},
    {"VIEW_CLOSED",
     "The current preview or call is no longer active or operation is ending. Remove old pixels and controls immediately. This is a UI consequence, distinct from the call controller’s VIEW_END event.",
     "U11  U.LIVE -> HOME  [Session ended or mode changed]  Remove frame and controls.", 1154},
    {"UI_COMMAND",
     "A deliberate press is valid for this screen, refreshed session and resident. Emit the corresponding answer, hangup or credential request. An old touch must not apply to the next screen.",
     "U12  U.LIVE -> LIVE  [Validated indoor action]  Emit typed call or access request.", 1164},
    {"BACK",
     "The resident leaves STATUS while no blocking alert requires it. Return to HOME. Navigation cannot silence, acknowledge or clear any fault.",
     "U15  U.STATUS -> HOME  [No blocking alert]  Return home.", 1173},
    {"ACK_KEY",
     "The operator selects one displayed incident and presses acknowledge. Send its exact incident ID to the matching fault instance. This is the UI input stage, before the fault machine accepts ACK.",
     "U16  U.STATUS -> STATUS  [Authorized indoor acknowledgement]  Send ACK for selected fault only.", 1183},
    {"PANEL_RESET",
     "The panel has passed its service test and all controls are neutral. On authorized reset discard stale touches and redraw HOME before accepting commands.",
     "U17  U.FAILED -> HOME  [Authorized test passes]  Clear stale input. Force redraw.", 1192},
    {"ASSERT",
     "The specific detector reports a qualified problem, or an active incident was recovered at boot. For example, missed strike pickup raises E11. ASSERT starts or reopens its incident. Every other detector still runs independently.",
     "F01  F.CLEAR -> ACTIVE  [Qualified fault or retained active cause]  Record first occurrence. Apply mask." "\n"
     "F09  F.LATCHED -> ACTIVE  [Cause returns]  Raise again. Preserve audit history.", 1203},
    {"RESTORE",
     "Boot recovery finds a remembered manual incident whose physical cause is already absent. Restore its restriction in LATCHED before enabling entry, without inventing a new sensor failure.",
     "F02  F.CLEAR -> LATCHED  [Remembered latch, cause absent]  Restore mask and incident ID.", 1213},
    {"CAUSE_GONE",
     "The actual cause has been absent continuously for the required dwell and the recovery check passes. An automatic incident clears. A manual incident moves to LATCHED and retains its restriction.",
     "F03  F.ACTIVE -> LATCHED  [Stable and manual reset required]  Preserve incident and mask." "\n"
     "F04  F.ACTIVE -> CLEAR  [Stable and automatic recovery]  Archive and recompute masks." "\n"
     "F06  F.ACKED -> LATCHED  [Stable and manual reset required]  Preserve incident and mask." "\n"
     "F07  F.ACKED -> CLEAR  [Stable and automatic recovery]  Archive and recompute masks.", 1223},
    {"ACK",
     "An authorized acknowledgement arrives for the exact active incident. Silence only the permitted reminder. Keep the visible indication, restriction and original fault history.",
     "F05  F.ACTIVE -> ACKED  [Authorized for this incident]  Record operator. Mute allowed reminder.", 1233},
    {"ESCALATE",
     "An acknowledged incident worsened or its reminder interval expired while still active. Return to ACTIVE and resume the permitted annunciation. A stable CAUSE_GONE takes precedence.",
     "F08  F.ACKED -> ACTIVE  [New severity or reminder due]  Resume permitted annunciation.", 1243},
    {"CLEAR_KEY",
     "After the physical repair, successful test and stable dwell, a local operator clears this specific retained incident. Require durable clearance before removing its mask. A returning cause takes precedence.",
     "F10  F.LATCHED -> CLEAR  [Authorized, stable and tested]  Persist clearance. Recompute all masks.", 1253},
    {"SERVICE_OPEN",
     "The supervisor already owns exclusive maintenance mode and the local operator session is still valid. Open the service menu and arm its lifetime. This follows ADMIN_ENTER or REPAIR_ENTER.",
     "M01  M.IDLE -> MENU  [MAINT and operator valid]  Start bounded service session.", 1264},
    {"EDIT",
     "An authorized operator chooses enrollment, revocation or settings. Work on a separate versioned draft. Do not modify the active access policy while collecting input.",
     "M02  M.MENU -> DRAFT  [Enrollment, revocation or settings]  Start isolated draft with new version.", 1274},
    {"UPDATE",
     "A permitted operator requests an update with stable mains, a safe inactive slot and enough session time. Begin staging there. This request alone never marks an image bootable.",
     "M03  M.MENU -> STAGE  [Stable mains and inactive slot ready]  Write only inactive slot. Track progress.", 1283},
    {"EXIT_KEY",
     "The operator chooses to leave the menu and no write is underway. Move to FINISH and signal the supervisor. A cancellation during a transaction must use the separate write-fencing path.",
     "M04  M.MENU -> FINISH  [No pending write]  Signal SERVICE_EXIT.", 1294},
    {"EDIT_BAD",
     "The edit was cancelled, failed validation or exceeded its time window. Erase staged secrets and return to the menu while preserving the active version.",
     "M05  M.DRAFT -> MENU  [Cancelled, invalid or expired]  Erase draft and temporary biometrics.", 1303},
    {"EDIT_OK",
     "The proposed change passes validation and the operator explicitly confirms it before expiry. Begin the journal write. A successful edit validation is still not a durable change.",
     "M06  M.DRAFT -> COMMIT  [Validated and confirmed]  Start atomic journal commit.", 1312},
    {"WRITE_BAD",
     "The storage write failed, readback disagreed or the commit deadline arrived without proof of success. Preserve the previous verified copy and raise E20. Uncertain persistence must not authorize new entry.",
     "M07  M.COMMIT -> FINISH  [Write error, uncertainty or timeout]  Keep old valid copy. Raise E20.", 1322},
    {"WRITE_OK",
     "The new journal entry is durable and its readback matches before timeout. Record the new version and exit to a verified reboot. Previously issued permissions must not cross policy versions.",
     "M08  M.COMMIT -> FINISH  [Durable and verified]  Record new version. Exit to reboot.", 1332},
    {"UPDATE_BAD",
     "The image fails origin, version, hardware-target or readback checks, transfer is interrupted, or staging expires. Invalidate the candidate and keep the previous verified image. A later boot failure uses TRIAL_BAD or TRIAL_FAIL.",
     "M09  M.STAGE -> FINISH  [Invalid, interrupted or expired]  Invalidate candidate. Record E21.", 1342},
    {"UPDATE_OK",
     "Manifest, signature, target, version and programmed contents have been verified before expiry. Mark one trial atomically and request reboot. Confirm the new firmware only after its mandatory startup tests.",
     "M10  M.STAGE -> FINISH  [Readback and manifest verified]  Atomically mark one trial. Request reboot.", 1352},
    {"EXIT_PENDING",
     "FINISH keeps requesting SERVICE_EXIT until the supervisor leaves maintenance. If the message has not arrived yet, M11 repeats it without rewriting flash. On acceptance S18 leaves MAINT and G5 returns the service machine to IDLE.",
     "M11  M.FINISH -> FINISH  [Supervisor still in MAINT]  Repeat SERVICE_EXIT without rewriting.", 1363},
    {"OTHERWISE",
     "This is the final branch of every state, not an input to post. If no earlier event and guard match, hold the current state and existing deadlines. Discard unmatched commands. Self-loops such as FRAME or ACK_KEY execute an action, unlike this fallback.",
     "Every region holds its current state if no rule matches.", 1430},
};
int main(int argc, char **argv)
{
    if (argc == 1) {
        demo();
        checks();
        return EXIT_SUCCESS;
    }
    for (size_t i = 0; i < sizeof dictionary / sizeof dictionary[0]; ++i) {
        const struct entry *e = &dictionary[i];
        if (strcmp(argv[1],"--list") == 0) { puts(e->name); continue; }
        if (strcmp(argv[1],e->name) == 0) {
            printf("%s  |  source line %u\n%s\n\n%s\n",e->name,e->line,e->text,e->uses);
            return EXIT_SUCCESS;
        }
    }
    if (strcmp(argv[1],"--list") == 0) return EXIT_SUCCESS;
    fputs("Unknown event. Run with --list and use the exact uppercase name.\n", stderr);
    return EXIT_FAILURE;
}
