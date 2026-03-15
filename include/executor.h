#pragma once
#include "common.h"

namespace sz {

class Shell;

// ─────────────────────────────────────────────────────────────────────────────
//  Executor — runs a parsed Script, handling pipelines, redirections,
//  && / || chaining, and background jobs.
// ─────────────────────────────────────────────────────────────────────────────
class Executor {
public:
    explicit Executor(Shell& shell);

    ExecResult run_script(const Script& script);
    ExecResult run_pipeline(const Pipeline& pipeline);
    ExecResult run_command(const Command& cmd);

private:
    Shell& m_shell;

    ExecResult run_pipeline_impl(const Pipeline& pipeline);
};

} // namespace sz
