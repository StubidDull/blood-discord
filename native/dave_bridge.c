// A small bridge between Blood and libdave, Discord's end-to-end encryption library.
//
// libdave hands back memory and many separate handles. This file keeps them together in one
// object, so the Blood side only passes numbers and byte buffers.
//
// It never enables libdave's "passthrough" mode: without a valid key, nothing is sent or played.
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dave/dave.h"

#define MAX_USERS 64

typedef struct {
    uint64_t id;  // 0 = free slot
    DAVEDecryptorHandle decryptor;
} User;

typedef struct {
    uint64_t self_id;
    DAVESessionHandle session;
    DAVEEncryptorHandle encryptor;
    User users[MAX_USERS];
} Dave;

static void log_problem(DAVELoggingSeverity severity, const char* file, int line, const char* msg) {
    (void)file;
    (void)line;
    if (severity == DAVE_LOGGING_SEVERITY_ERROR) fprintf(stderr, "[libdave] %s\n", msg);
}

static void id_text(uint64_t id, char out[24]) { snprintf(out, 24, "%" PRIu64, id); }

static User* find_user(Dave* d, uint64_t id) {
    for (int i = 0; i < MAX_USERS; i++)
        if (d->users[i].id == id) return &d->users[i];
    return NULL;
}

// Copies libdave's buffer to ours and frees it. Returns the length, or -1 if it doesn't fit.
static int64_t take_buffer(uint8_t* data, size_t len, uint8_t* out, size_t cap) {
    int64_t result = 0;
    if (data && len > 0) {
        if (len <= cap) {
            memcpy(out, data, len);
            result = (int64_t)len;
        } else {
            result = -1;
        }
    }
    if (data) daveFree(data);
    return result;
}

static void give_receive_key(Dave* d, User* u) {
    char id[24];
    id_text(u->id, id);
    DAVEKeyRatchetHandle key = daveSessionGetKeyRatchet(d->session, id);
    if (!key) return;
    daveDecryptorTransitionToKeyRatchet(u->decryptor, key);  // libdave copies the key
    daveKeyRatchetDestroy(key);
}

void bd_dave_free(Dave* d) {
    if (!d) return;
    for (int i = 0; i < MAX_USERS; i++)
        if (d->users[i].decryptor) daveDecryptorDestroy(d->users[i].decryptor);
    if (d->encryptor) daveEncryptorDestroy(d->encryptor);
    if (d->session) daveSessionDestroy(d->session);
    free(d);
}

Dave* bd_dave_new(uint64_t self_id) {
    daveSetLogSinkCallback(log_problem);
    Dave* d = calloc(1, sizeof *d);
    if (!d) return NULL;
    d->self_id = self_id;
    d->session = daveSessionCreate(NULL, NULL, NULL, NULL);
    d->encryptor = daveEncryptorCreate();
    if (!d->session || !d->encryptor) {
        bd_dave_free(d);
        return NULL;
    }
    return d;
}

uint32_t bd_dave_max_version(void) { return daveMaxSupportedProtocolVersion(); }

// Starts a new, empty encryption group. Needed at the start and after errors.
void bd_dave_init(Dave* d, uint32_t version, uint64_t group_id) {
    char id[24];
    id_text(d->self_id, id);
    daveSessionInit(d->session, (uint16_t)version, group_id, id);
}

int64_t bd_dave_key_package(Dave* d, uint8_t* out, size_t cap) {
    uint8_t* data = NULL;
    size_t len = 0;
    daveSessionGetMarshalledKeyPackage(d->session, &data, &len);
    return take_buffer(data, len, out, cap);
}

void bd_dave_external_sender(Dave* d, const uint8_t* data, size_t len) {
    daveSessionSetExternalSender(d->session, data, len);
}

// Returns 1 if the user is known now, 0 if there is no room.
int32_t bd_dave_add_user(Dave* d, uint64_t user_id) {
    if (user_id == 0) return 0;
    if (user_id == d->self_id || find_user(d, user_id)) return 1;
    User* slot = find_user(d, 0);
    if (!slot) return 0;
    slot->decryptor = daveDecryptorCreate();
    if (!slot->decryptor) return 0;
    slot->id = user_id;
    char id[24];
    id_text(user_id, id);
    daveSessionAddRecognizedUser(d->session, id);
    give_receive_key(d, slot);  // does nothing while there is no group yet
    return 1;
}

void bd_dave_remove_user(Dave* d, uint64_t user_id) {
    User* u = user_id ? find_user(d, user_id) : NULL;
    if (!u) return;
    char id[24];
    id_text(user_id, id);
    daveSessionRemoveRecognizedUser(d->session, id);
    daveDecryptorDestroy(u->decryptor);
    u->decryptor = NULL;
    u->id = 0;
}

// Returns the length of the answer to send, 0 if there is none, -1 if it doesn't fit.
int64_t bd_dave_proposals(Dave* d, const uint8_t* data, size_t len, uint8_t* out, size_t cap) {
    uint8_t* answer = NULL;
    size_t answer_len = 0;
    daveSessionProcessProposals(d->session, data, len, &answer, &answer_len);
    return take_buffer(answer, answer_len, out, cap);
}

// 1 = joined the new group, 0 = ignored, -1 = failed.
int32_t bd_dave_commit(Dave* d, const uint8_t* data, size_t len) {
    DAVECommitResultHandle r = daveSessionProcessCommit(d->session, data, len);
    if (!r) return -1;
    int32_t result = daveCommitResultIsFailed(r) ? -1 : daveCommitResultIsIgnored(r) ? 0 : 1;
    daveCommitResultDestroy(r);
    return result;
}

// 1 = joined the group, -1 = failed.
int32_t bd_dave_welcome(Dave* d, const uint8_t* data, size_t len) {
    DAVEWelcomeResultHandle r = daveSessionProcessWelcome(d->session, data, len);
    if (!r) return -1;
    daveWelcomeResultDestroy(r);
    return 1;
}

// Gives every known user the key of the current group. Old keys stay valid for a few seconds.
void bd_dave_update_receivers(Dave* d) {
    for (int i = 0; i < MAX_USERS; i++)
        if (d->users[i].id) give_receive_key(d, &d->users[i]);
}

// Switches our own sending key to the current group. Returns 1 if there is a key.
int32_t bd_dave_update_sender(Dave* d, uint32_t ssrc) {
    char id[24];
    id_text(d->self_id, id);
    DAVEKeyRatchetHandle key = daveSessionGetKeyRatchet(d->session, id);
    if (!key) return 0;
    daveEncryptorAssignSsrcToCodec(d->encryptor, ssrc, DAVE_CODEC_OPUS);
    daveEncryptorSetKeyRatchet(d->encryptor, key);  // libdave copies the key
    daveKeyRatchetDestroy(key);
    return 1;
}

// Returns the encrypted length, or a negative libdave error code.
int64_t bd_dave_encrypt(Dave* d, uint32_t ssrc, const uint8_t* in, size_t len, uint8_t* out, size_t cap) {
    if (daveEncryptorGetMaxCiphertextByteSize(d->encryptor, DAVE_MEDIA_TYPE_AUDIO, len) > cap) return -100;
    size_t written = 0;
    DAVEEncryptorResultCode code =
      daveEncryptorEncrypt(d->encryptor, DAVE_MEDIA_TYPE_AUDIO, ssrc, in, len, out, cap, &written);
    return code == DAVE_ENCRYPTOR_RESULT_CODE_SUCCESS ? (int64_t)written : -(int64_t)code;
}

// Returns the decrypted length, a negative libdave error code, or -101 for an unknown user.
int64_t bd_dave_decrypt(Dave* d, uint64_t user_id, const uint8_t* in, size_t len, uint8_t* out, size_t cap) {
    User* u = user_id ? find_user(d, user_id) : NULL;
    if (!u) return -101;
    if (daveDecryptorGetMaxPlaintextByteSize(u->decryptor, DAVE_MEDIA_TYPE_AUDIO, len) > cap) return -100;
    size_t written = 0;
    DAVEDecryptorResultCode code =
      daveDecryptorDecrypt(u->decryptor, DAVE_MEDIA_TYPE_AUDIO, in, len, out, cap, &written);
    return code == DAVE_DECRYPTOR_RESULT_CODE_SUCCESS ? (int64_t)written : -(int64_t)code;
}
