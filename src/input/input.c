// SPDX-License-Identifier: MIT
/*
 * File: src/input/input.c
 * Description: Input handling functions for ktul.
 */

#include "input.h"
#include "../handle/handle.h"
#include "../command/command.h"

#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/**
 * @brief Checks whether an address exists in a list of addresses.
 *
 * @details Iterates through the provided list and compares each entry
 *          with the specified address using strcmp(). Returns immediately
 *          when a matching address is found.
 *
 * @param list Array of address strings to search.
 * @param count Number of entries in the address list.
 * @param addr Address string to search for.
 *
 * @return int 1 if the address is found, 0 if it is not found or either
 *             list or addr is NULL.
 */
static int address_exists(char **list, uint32_t count, const char *addr)
{
	if (!list || !addr) {
		return 0;
	}
	for (uint32_t i = 0; i < count; i++) {
		if (strcmp(list[i], addr) == 0) {
			return 1;
		}
	}
	return 0;
}

/**
 * @brief Removes all double-quote characters from a string.
 *
 * @details Modifies the input string in place by copying all characters
 *          except double quotes ('"') toward the beginning of the buffer.
 *          The resulting string is null-terminated.
 *
 * @param str Null-terminated string to process.
 *
 * @note The original string is modified directly.
 * @note The function assumes str is a valid, writable, null-terminated
 *       string.
 */
static void strip_quotes(char *str)
{
	size_t len = strlen(str);
	size_t dst = 0;
	for (size_t src = 0; src < len; src++) {
		if (str[src] != '"') {
			str[dst++] = str[src];
		}
	}
	str[dst] = '\0';
}

/**
 * @brief Get the emailing list object
 * 
 * @param input Input string containing email addresses and roles.
 * @return char*** emailing list array, where [0] is maintainers and [1] is others.
 * @return NULL on error.
 */
char ***get_emailing_list(const char *input)
{
	if (input == NULL) {
		handle_error("Invalid argument provided to get_emailing_list.");
		return NULL;
	}

	char ***emailing_list = (char ***)calloc(2, sizeof(*emailing_list));
	if (!emailing_list) {
		handle_error("Failed to allocate memory for emailing list.");
		return NULL;
	}

	char **maintainers = NULL;
	char **others = NULL;
	uint32_t m_count = 0;
	uint32_t o_count = 0;

	const char *line_start = input;

	while (*line_start != '\0') {
		const char *line_end = strchr(line_start, '\n');
		size_t line_len = line_end ? (size_t)(line_end - line_start) :
					     strlen(line_start);

		const char *email_end = memchr(line_start, '>', line_len);
		const char *search_from = email_end ? (email_end + 1) :
						      line_start;
		size_t rem_len = line_len - (size_t)(search_from - line_start);
		const char *role_paren = memchr(search_from, '(', rem_len);

		if (role_paren != NULL) {
			size_t addr_len = (size_t)(role_paren - line_start);
			while (addr_len > 0 &&
			       (line_start[addr_len - 1] == ' ' ||
				line_start[addr_len - 1] == '\t')) {
				addr_len--;
			}

			char *addr = strndup(line_start, addr_len);
			size_t role_len =
				line_len - (size_t)(role_paren - line_start);
			char *role = strndup(role_paren, role_len);

			if (addr && role) {
				strip_quotes(addr);

				int is_maint =
					(strcasestr(role, "maintainer") !=
					 NULL);

				if (!address_exists(maintainers, m_count,
						    addr) &&
				    !address_exists(others, o_count, addr)) {
					if (is_maint) {
						char **tmp = (char **)realloc(
							(void *)maintainers,
							(m_count + 2) *
								sizeof(char *));
						if (tmp != NULL) {
							maintainers = tmp;
							maintainers[m_count++] =
								addr;
							maintainers[m_count] =
								NULL;
							addr = NULL;
						}
					} else {
						char **tmp = (char **)realloc(
							(void *)others,
							(o_count + 2) *
								sizeof(char *));
						if (tmp != NULL) {
							others = tmp;
							others[o_count++] =
								addr;
							others[o_count] = NULL;
							addr = NULL;
						}
					}
				}
			}
			free(addr);
			free(role);
		}

		if (!line_end) {
			break;
		}
		line_start = line_end + 1;
	}

	emailing_list[0] = maintainers;
	emailing_list[1] = others;
	return emailing_list;
}

/**
 * @brief Create a formatted email list string from the emailing list object.
 * 
 * @param input Emailing list object containing maintainers and others.
 * @param flags Flags to control the output format (e.g., FLAG_NO_CC).
 * @return char* Formatted email list string.
 * @return NULL on error.
 */
char *create_email_list(char ***input, uint32_t flags)
{
	if (input == NULL) {
		handle_error("Invalid argument provided to create_email_list.");
		return NULL;
	}

	char **maintainers = input[0];
	char **others = (flags & FLAG_NO_CC) ? NULL : input[1];

	const char *to_prefix = "--to=\"";
	const char *cc_prefix = "--cc=\"";
	const char *suffix = "\" \\\n";
	size_t to_prefix_len = strlen(to_prefix);
	size_t cc_prefix_len = strlen(cc_prefix);
	size_t suffix_len = strlen(suffix);
	size_t email_list_len = 1;

	if (maintainers) {
		for (size_t i = 0; maintainers[i] != NULL; ++i) {
			email_list_len += to_prefix_len + suffix_len +
					  strlen(maintainers[i]);
		}
	}

	if (others) {
		for (size_t i = 0; others[i] != NULL; ++i) {
			email_list_len +=
				cc_prefix_len + suffix_len + strlen(others[i]);
		}
	}

	char *email_list = (char *)malloc(email_list_len);

	if (email_list == NULL) {
		handle_error("Failed to allocate memory for email list.");
		return NULL;
	}

	char *cursor = email_list;

	if (maintainers) {
		for (size_t i = 0; maintainers[i] != NULL; ++i) {
			size_t address_len = strlen(maintainers[i]);

			(void)memcpy(cursor, to_prefix, to_prefix_len);
			cursor += to_prefix_len;
			(void)memcpy(cursor, maintainers[i], address_len);
			cursor += address_len;
			(void)memcpy(cursor, suffix, suffix_len);
			cursor += suffix_len;
		}
	}

	if (others) {
		for (size_t i = 0; others[i] != NULL; ++i) {
			size_t address_len = strlen(others[i]);

			(void)memcpy(cursor, cc_prefix, cc_prefix_len);
			cursor += cc_prefix_len;
			(void)memcpy(cursor, others[i], address_len);
			cursor += address_len;
			(void)memcpy(cursor, suffix, suffix_len);
			cursor += suffix_len;
		}
	}

	*cursor = '\0';

	return email_list;
}

/**
 * @brief Free the memory allocated for the emailing list object.
 * 
 * @param emailing_list Emailing list object to be freed.
 */
void free_emailing_list(char ***emailing_list)
{
	if (emailing_list == NULL) {
		return;
	}

	for (size_t i = 0; i < 2; ++i) {
		if (emailing_list[i] != NULL) {
			for (size_t j = 0; emailing_list[i][j] != NULL; ++j) {
				free(emailing_list[i][j]);
			}
			free((void *)emailing_list[i]);
		}
	}

	free((void *)emailing_list);
}
