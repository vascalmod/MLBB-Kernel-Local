ANTI-CRACK INTEGRATION — UNIVERSAL TUTORIAL
===============================================

Use this when the target project has a different Main.cpp structure.

CORE RULE
---------
Do not depend on Main.cpp line numbers, function names, or the exact layout of the reference project.

Do not manually copy the anti-crack implementation into Main.cpp.

Use the supplied anti-crack modules as-is, then connect their existing API to the equivalent points in the target Main.cpp.

UNIVERSAL INTEGRATION
---------------------

1. ADD THE EXISTING INTEGRITY MODULE

Make the target project able to use the supplied IntegrityGuard module.

Do not recreate its checks in Main.cpp.

The reusable API to integrate is:

- IntegrityGuard::ig_check_initialized()
- IntegrityGuard::ig_check_auth()
- IntegrityGuard::ig_check_valid()
- IntegrityGuard::ig_check_session()
- IntegrityGuard::ig_check_all()
- IntegrityGuard::ig_get_guard_count()
- IntegrityGuard::ig_is_authenticated()
- IntegrityGuard::ig_is_shutting_down()
- IntegrityGuard::ig_tamper_detected()
- IntegrityGuard::ig_signal_tamper()
- IntegrityGuard::ig_complete_login()
- IntegrityGuard::ig_commit_auth()
- IntegrityGuard::ig_commit_valid()
- IntegrityGuard::ig_commit_session()
- IntegrityGuard::ig_seal_shutdown()
- IntegrityGuard::ig_start_periodic()

2. FIND THE TARGET PROJECT'S STARTUP POINT

In any Main.cpp, locate the code that runs once when the native module/application starts.

At that point establish the initial integrity state:

- shutdown = false
- auth = false
- valid = false
- session = false
- start the periodic integrity checker

Do this once during startup.

Do not place startup initialization inside a repeatedly called render/update function.

3. FIND THE LOGIN/AUTHENTICATION ENTRY POINT

Locate the real authentication entry point in the target project.

This may be called Login, login, Authenticate, Auth, CheckLogin, ValidateKey, Connect, or something else.

Before continuing with authentication, check the existing global tamper state.

Target flow:

authentication begins
-> check tamper state
-> reject/stop when tamper is already active
-> otherwise continue with the existing authentication process

Do not replace the existing authentication request or response handling.

4. FIND THE AUTHENTICATION SUCCESS POINT

Locate the exact place where the target project has already determined that authentication succeeded.

Examples of the semantic point:

- server response accepted
- key/session accepted
- login marked successful
- authenticated flag becomes true
- valid user state is established

Immediately at that successful point, call:

IntegrityGuard::ig_complete_login()

This is the universal success integration point.

Do not call it merely because a request was sent.
Do not call it before the server result is accepted.

5. FIND EVERY AUTHENTICATION FAILURE/INVALIDATION PATH

Locate every path that causes authentication to fail, expire, become invalid, or be cleared.

This includes the project's equivalent of:

- invalid key
- expired key
- rejected server response
- malformed/failed authentication result
- logout/reset
- session invalidation

Those paths must clear the same guard states used by the successful-login flow:

- IntegrityGuard::ig_commit_auth(false)
- IntegrityGuard::ig_commit_valid(false)
- IntegrityGuard::ig_commit_session(false)

Keep these calls together where the project clears authentication state.

6. CHECK FOR TAMPER AFTER SENSITIVE AUTHENTICATION WORK

If the target login flow performs network/authentication work before finalizing the session, keep a second tamper check after the response/validation stage.

Target flow:

request
-> receive result
-> perform existing response validation
-> check IntegrityGuard::ig_tamper_detected()
-> only then finalize the normal success/failure path

Do not treat a tamper check as a replacement for the project's normal server validation.

7. FIND THE MAIN RUNTIME/UPDATE LOOP

Locate the target application's continuously executing native logic.

It may be:

- an update loop
- worker thread
- game/runtime loop
- state-monitor thread
- periodic service
- main processing function

At a suitable recurring point, use the existing integrity state:

- IntegrityGuard::ig_tamper_detected()
- IntegrityGuard::ig_is_authenticated()

The target project should not continue treating the session as valid when the integrity system has entered its tampered state.

When the existing project's enforcement condition is reached, use its normal invalidation/shutdown path and seal shutdown with:

IntegrityGuard::ig_seal_shutdown(true)

Do not put the entire integrity scanner into the render loop.

8. START THE PERIODIC SCANNER SEPARATELY

The supplied IntegrityGuard already owns the periodic integrity checks.

Start it once from the target startup path with:

IntegrityGuard::ig_start_periodic()

Do not duplicate its library scan or resolver scan in Main.cpp.

The scanner already covers:

- executable shared-library ownership inspection
- selected network/TLS/curl symbol ownership checks
- getaddrinfo ownership inspection
- consecutive-failure tracking
- tamper signaling after persistent failures

9. OPTIONAL REPORTING INTEGRATION

If the target project uses the supplied Telegram reporting module, do not rebuild the reporting system.

Locate the target project's existing background tamper watcher, security watcher, or equivalent worker.

At the point where the watcher confirms the required persistent tamper condition, call:

TelegramReporter::Dispatch(...)

Pass the target project's available detection/checkpoint/device/runtime information using the existing ReportPayload/Dispatch interface.

Do not send reports directly from every individual integrity check.

10. SHUTDOWN HANDLING

Locate the target project's real shutdown/unload/termination path.

Before the integrity background worker is allowed to continue after shutdown, use the existing shutdown state:

IntegrityGuard::ig_seal_shutdown(true)

The periodic checker already observes this state and exits accordingly.

UNIVERSAL MAPPING
----------------

Do not copy the reference project's structure.

Map by PURPOSE instead:

REFERENCE PURPOSE                  -> TARGET MAIN.CPP EQUIVALENT

Native startup                     -> module initialization/startup
Login entry                        -> authentication entry
Authentication success             -> accepted/validated login result
Authentication failure             -> every invalid/expired/rejected path
Post-request security gate         -> final point before session acceptance
Continuous enforcement             -> main runtime/worker/update logic
Background tamper watcher          -> existing security/background worker
Shutdown                           -> target unload/termination path

EXACT INTEGRATION ORDER
-----------------------

STARTUP
-> clear shutdown state
-> clear auth state
-> clear valid state
-> clear session state
-> start periodic integrity checking

LOGIN ENTRY
-> check existing tamper state
-> continue normal authentication

LOGIN RESULT
-> validate the existing server/auth result
-> check tamper state again where applicable

SUCCESS
-> IntegrityGuard::ig_complete_login()

FAILURE / EXPIRE / LOGOUT
-> IntegrityGuard::ig_commit_auth(false)
-> IntegrityGuard::ig_commit_valid(false)
-> IntegrityGuard::ig_commit_session(false)

RUNTIME
-> observe IntegrityGuard::ig_tamper_detected()
-> observe IntegrityGuard::ig_is_authenticated()
-> use the project's normal invalidation/enforcement path
-> IntegrityGuard::ig_seal_shutdown(true) when that path requires shutdown

BACKGROUND CHECKING
-> IntegrityGuard::ig_start_periodic() only once
-> do not duplicate the scanner in Main.cpp

REPORTING
-> existing watcher confirms persistent tamper
-> TelegramReporter::Dispatch(...)

WHAT MUST NOT CHANGE
--------------------

- Do not rewrite the existing authentication implementation.
- Do not move the actual integrity algorithms into Main.cpp.
- Do not duplicate the periodic scanner.
- Do not create another tamper-state system.
- Do not add line-number-dependent logic.
- Do not assume the target Main.cpp has the same function names as the reference project.
- Do not place initialization inside a repeated loop.
- Do not call ig_complete_login before authentication has actually succeeded.
- Do not remove the existing failure/reset paths.
- Do not make every individual check send a report.

INTEGRATION CHECKLIST
---------------------

A target Main.cpp is correctly integrated when:

[ ] Startup establishes the clean initial guard state.
[ ] The periodic integrity checker starts exactly once.
[ ] Authentication checks the existing tamper state.
[ ] Authentication success reaches ig_complete_login().
[ ] All relevant failure/expiry/reset paths clear auth/valid/session state.
[ ] A post-request tamper gate exists where the authentication flow requires it.
[ ] Runtime logic observes tamper/authenticated state.
[ ] Persistent tamper reaches the project's normal enforcement path.
[ ] Shutdown is sealed through ig_seal_shutdown(true) when appropriate.
[ ] Any reporting happens through the existing reporter/watcher path.
[ ] No integrity algorithm was duplicated inside Main.cpp.
[ ] No assumptions were made from the reference Main.cpp's exact structure.

REFERENCE IMPLEMENTATION PATTERN
---------------------------------

The supplied reference Main.cpp demonstrates the pattern rather than a structure that must be copied:

- startup initializes the guard states and starts monitoring
- login checks tamper before and during authentication
- accepted authentication calls ig_complete_login()
- invalid authentication clears auth/valid/session
- runtime checks tamper/authenticated state
- a background watcher dispatches a report after its condition is met
- shutdown state stops the monitoring workers

For another project, reproduce this FLOW at the equivalent semantic points in that project's existing Main.cpp.

END
