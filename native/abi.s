# MS x64 and MinGW x64 stack probes both preserve RAX and leave RSP to the caller.
.text
.globl __chkstk
__chkstk:
    jmp ___chkstk_ms
.globl blood_restore_abnormal_exit
blood_restore_abnormal_exit:
    jmp __blood_default_blood_restore_abnormal_exit
.globl blood_restore_abnormal_exit_async
blood_restore_abnormal_exit_async:
    jmp __blood_default_blood_restore_abnormal_exit_async
.globl blood_rt_scope_unwind
blood_rt_scope_unwind:
    jmp __blood_default_blood_rt_scope_unwind
