
add_executable(th08_worker env/worker.cpp env/obs.cpp env/policy.cpp)
th08_options(th08_worker)
# The policy forward pass does not touch game state: let it use the host's vector units.
set_source_files_properties(env/policy.cpp PROPERTIES COMPILE_OPTIONS "-march=native")
