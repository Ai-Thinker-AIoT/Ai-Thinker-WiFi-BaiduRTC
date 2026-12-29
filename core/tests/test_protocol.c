#include <stdio.h>
#include <string.h>

#include "axk_rtc_protocol.h"

static int check_msg(const char *name, const char *text, size_t len,
                     axk_rtc_msg_type_t type, axk_rtc_message_t *msg)
{
    axk_rtc_msg_type_t got = axk_protocol_parse_text(text, len, msg);

    if (got != type) {
        printf("  %s ... FAIL (type=%d, expected=%d)\n", name, (int)got, (int)type);
        return 1;
    }
    printf("  %s ... PASS\n", name);
    return 0;
}

int test_protocol(void)
{
    int failures = 0;
    axk_rtc_message_t msg;
    const char *ae = "[AE]:hello|||[session_id]:123&[finish]:true";
    const char *done = "DONE";
    const char *interrupt = "[E]:[INTERRUPT]";
    const char *voice_interrupt = "[E]:[VOICE_INTERRUPT]";
    const char *leaving = "[E]:[LEAVING]";
    const char *answer = "[A]:normal";
    const char *asr = "[Q]:打开空调";

    if (check_msg("parse [AE] answer end", ae, strlen(ae),
                  AXK_RTC_MSG_ANSWER, &msg) == 0) {
        if (msg.ans_type != AXK_ANSWER_END || !msg.is_final ||
            msg.text_len != 5 || memcmp(msg.text, "hello", 5) != 0) {
            printf("  [AE] content ... FAIL\n");
            failures++;
        } else {
            printf("  [AE] content ... PASS\n");
        }
    } else {
        failures++;
    }

    if (check_msg("parse DONE", done, strlen(done),
                  AXK_RTC_MSG_DONE, &msg) == 0) {
        if (!msg.is_final) {
            printf("  DONE final ... FAIL\n");
            failures++;
        } else {
            printf("  DONE final ... PASS\n");
        }
    } else {
        failures++;
    }

    if (check_msg("parse [E]:[INTERRUPT]", interrupt, strlen(interrupt),
                  AXK_RTC_MSG_EVENT, &msg) == 0) {
        if (msg.event != AXK_EVT_INTERRUPT) {
            printf("  interrupt event ... FAIL\n");
            failures++;
        } else {
            printf("  interrupt event ... PASS\n");
        }
    } else {
        failures++;
    }

    if (check_msg("parse [E]:[VOICE_INTERRUPT]", voice_interrupt,
                  strlen(voice_interrupt), AXK_RTC_MSG_EVENT, &msg) == 0) {
        if (msg.event != AXK_EVT_INTERRUPT) {
            printf("  voice interrupt event ... FAIL\n");
            failures++;
        } else {
            printf("  voice interrupt event ... PASS\n");
        }
    } else {
        failures++;
    }

    if (check_msg("parse [E]:[LEAVING]", leaving, strlen(leaving),
                  AXK_RTC_MSG_EVENT, &msg) == 0) {
        if (msg.event != AXK_EVT_LEAVING) {
            printf("  leaving event ... FAIL\n");
            failures++;
        } else {
            printf("  leaving event ... PASS\n");
        }
    } else {
        failures++;
    }

    if (check_msg("parse [A] final unchanged", answer, strlen(answer),
                  AXK_RTC_MSG_ANSWER, &msg) == 0) {
        if (msg.ans_type != AXK_ANSWER_FINAL || !msg.is_final ||
            msg.text_len != 6 || memcmp(msg.text, "normal", 6) != 0) {
            printf("  [A] content ... FAIL\n");
            failures++;
        } else {
            printf("  [A] content ... PASS\n");
        }
    } else {
        failures++;
    }

    if (check_msg("parse [Q] final unchanged", asr, strlen(asr),
                  AXK_RTC_MSG_QUESTION, &msg) == 0) {
        if (!msg.is_final || msg.text_len == 0) {
            printf("  [Q] content ... FAIL\n");
            failures++;
        } else {
            printf("  [Q] content ... PASS\n");
        }
    } else {
        failures++;
    }

    return failures;
}
