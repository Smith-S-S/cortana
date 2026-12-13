#pragma once

/**
 * Personal knowledge base served to the AI through the "self.personal.get_info" MCP tool.
 *
 * TEMPLATE: copy this file to personal_info.h (same folder) and fill in your own details.
 * personal_info.h is git-ignored so private details never reach the repository.
 * If personal_info.h is missing, the firmware builds with this placeholder text.
 */
static const char* kPersonalInfo = R"(About the user:
- Name: (your name)
- Add any facts you want the assistant to know about you here.)";
