// Unit tests for src/update_check.h (version parsing, comparison, GitHub JSON).

#include <stdio.h>
#include <string.h>

#include "../src/update_check.h"

static int failure_count;

static void expect(const char *name,int condition)
{
	if (condition)
	{
		printf("pass %s\n",name);
	}
	else
	{
		failure_count++;
		printf("FAIL %s\n",name);
	}
}

int main(void)
{
	update_version_t a, b;
	update_release_info_t info;
	const char *json;

	setvbuf(stdout,NULL,_IONBF,0);

	// Version parsing
	expect("parse 3.7-i18n",update_parse_version("3.7-i18n",&a) && a.part[0]==3 && a.part[1]==7 && a.part[2]==0 && a.part[3]==0);
	expect("parse v3.8.1.2",update_parse_version("v3.8.1.2",&b) && b.part[0]==3 && b.part[1]==8 && b.part[2]==1 && b.part[3]==2);
	expect("parse V3.10",update_parse_version("V3.10",&a) && a.part[0]==3 && a.part[1]==10 && a.part[2]==0 && a.part[3]==0);
	expect("reject empty",!update_parse_version("",&a));
	expect("reject null",!update_parse_version(NULL,&a));
	expect("reject single part",!update_parse_version("3",&a));
	expect("reject trailing dot",!update_parse_version("3.8.",&a));
	expect("reject double dot",!update_parse_version("3..8",&a));
	expect("reject alpha junk",!update_parse_version("3.8abc",&a));
	expect("reject 5 parts",!update_parse_version("1.2.3.4.5",&a));
	expect("reject overflow digits",!update_parse_version("3.1234567",&a));

	// Version comparison
	update_parse_version("3.8.0.0",&a);
	update_parse_version("3.7-i18n",&b);
	expect("3.8 > 3.7-i18n",update_compare_versions(&a,&b) == 1);
	expect("3.7-i18n < 3.8",update_compare_versions(&b,&a) == -1);
	update_parse_version("3.8-i18n",&b);
	expect("3.8 == 3.8-i18n",update_compare_versions(&a,&b) == 0);
	update_parse_version("3.10",&b);
	expect("3.10 > 3.8",update_compare_versions(&b,&a) == 1);
	update_parse_version("3.8.0.1",&b);
	expect("3.8.0.1 > 3.8.0.0",update_compare_versions(&b,&a) == 1);

	// Real-shaped GitHub JSON
	json = "{\"url\":\"x\",\"assets\":[{\"tag_name\":\"9.9.9\",\"name\":\"a.exe\"}],\"tag_name\":\"3.9-i18n\",\"draft\":false,\"prerelease\":false,\"body\":\"line1\\n\\\"tag_name\\\":\\\"8.8\\\"\"}";
	expect("parse release ignores nested assets and body",
		update_parse_github_release(json,strlen(json),&info) == UPDATE_PARSE_OK &&
		strcmp(info.tag,"3.9-i18n") == 0 &&
		info.version.part[0]==3 && info.version.part[1]==9);

	// Nested key must NOT satisfy tag_name
	json = "{\"assets\":[{\"tag_name\":\"9.9\"}],\"draft\":false,\"prerelease\":false}";
	expect("reject missing top-level tag_name",update_parse_github_release(json,strlen(json),&info) == UPDATE_PARSE_ERROR);

	// Draft & prerelease skipped
	json = "{\"tag_name\":\"4.0\",\"draft\":true,\"prerelease\":false}";
	expect("skip draft release",update_parse_github_release(json,strlen(json),&info) == UPDATE_PARSE_SKIPPED);
	json = "{\"tag_name\":\"4.0-rc1\",\"draft\":false,\"prerelease\":true}";
	expect("skip prerelease",update_parse_github_release(json,strlen(json),&info) == UPDATE_PARSE_SKIPPED);

	// Malformed JSON / wrong type / truncated / invalid tag
	json = "{\"tag_name\":null,\"draft\":false,\"prerelease\":false}";
	expect("reject null tag_name",update_parse_github_release(json,strlen(json),&info) == UPDATE_PARSE_ERROR);
	json = "{\"tag_name\":\"bad-tag\",\"draft\":false,\"prerelease\":false}";
	expect("reject unparseable tag",update_parse_github_release(json,strlen(json),&info) == UPDATE_PARSE_ERROR);
	json = "{\"tag_name\":\"3.9\"";
	expect("reject truncated JSON",update_parse_github_release(json,strlen(json),&info) == UPDATE_PARSE_ERROR);
	expect("reject empty JSON",update_parse_github_release("",0,&info) == UPDATE_PARSE_ERROR);
	expect("reject oversized len",update_parse_github_release("{}",UPDATE_MAX_JSON_LEN + 1,&info) == UPDATE_PARSE_ERROR);

	// Real-shaped 3.7-i18n after keys in arbitrary order
	json = "{\"prerelease\":false,\"draft\":false,\"tag_name\":\"3.7-i18n\",\"extra\":{\"a\":1}}";
	expect("parse reordered keys",update_parse_github_release(json,strlen(json),&info) == UPDATE_PARSE_OK && strcmp(info.tag,"3.7-i18n") == 0);

	printf("%s: %d assertion(s) failed\n",failure_count ? "FAILURE" : "SUCCESS",failure_count);
	return failure_count ? 1 : 0;
}
