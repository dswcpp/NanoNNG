#include "nng/supplemental/nanolib/conf.h"
#include "nng/supplemental/nanolib/cvector.h"
#include "nuts.h"

#include <unistd.h>

#if defined(ENABLE_NANOMQ_TESTS)
#define OLD_CONF_PATH                                            \
	"../../../../../nng/src/supplemental/nanolib/test_conf/" \
	"nmq_old_test.conf"
#define CONF_PATH \
	"../../../../../nng/src/supplemental/nanolib/test_conf/nmq_test.conf"
#else
#define OLD_CONF_PATH \
	"../../../../src/supplemental/nanolib/test_conf/nmq_old_test.conf"
#define CONF_PATH \
	"../../../../src/supplemental/nanolib/test_conf/nmq_test.conf"
#endif


conf *
get_test_conf(const char *conf_path)
{
	conf *nmq_conf = nng_zalloc(sizeof(conf));
	if(nmq_conf == NULL) {
		return NULL;
	}
	conf_init(nmq_conf);
	nmq_conf->conf_file = nng_strdup(conf_path);

	return nmq_conf;
}

void
test_get_size(void)
{
	char    *str_size1   = "3KB";
	char    *str_size2   = "2MB";
	char    *str_size3   = "1GB";
	char    *str_size_tb = "1TB";
	char    *str_size_0  = "0s";
	uint64_t size        = 0;

	NUTS_PASS(get_size(str_size1, &size));
	NUTS_TRUE(size == 3 * 1024);
	NUTS_PASS(get_size(str_size2, &size));
	NUTS_TRUE(size == 2 * 1024 * 1024);
	NUTS_PASS(get_size(str_size3, &size));
	NUTS_TRUE(size == 1 * 1024 * 1024 * 1024);

	NUTS_FAIL(get_size(str_size_tb, &size), -1);
	NUTS_FAIL(get_size(str_size_0, &size), -1);
}

void
test_get_time(void)
{
	char    *str_time_s = "12s";
	char    *str_time_m = "24m";
	char    *str_time_h = "6h";
	char    *str_dflt   = "12dflt";
	char    *str_fail   = "fail";
	uint64_t second     = 0;

	NUTS_PASS(get_time(str_time_s, &second));
	NUTS_TRUE(second == 12);
	NUTS_PASS(get_time(str_time_m, &second));
	NUTS_TRUE(second == 24 * 60);
	NUTS_PASS(get_time(str_time_h, &second));
	NUTS_TRUE(second == 6 * 3600);

	// TODO: Should this be considered as fail?
	NUTS_PASS(get_time(str_dflt, &second));

	NUTS_FAIL(get_time(str_fail, &second), -1);
}

void
test_conf_parse(void)
{
#ifndef NNG_PLATFORM_WINDOWS
	conf *nmq_conf = get_test_conf(OLD_CONF_PATH);
	NUTS_TRUE(nmq_conf != NULL);
	conf_parse(nmq_conf);
	NUTS_TRUE(strncmp(nmq_conf->url, "nmq-tcp://0.0.0.0:1883", 22) == 0);

	print_conf(nmq_conf);

	conf_fini(nmq_conf);
#endif
}

void
test_conf_parse_ver2(void)
{
	conf *nmq_conf = get_test_conf(CONF_PATH);
	NUTS_TRUE(nmq_conf != NULL);
	conf_parse_ver2(nmq_conf);
	NUTS_TRUE(strncmp(nmq_conf->url, "nmq-tcp://0.0.0.0:1883", 22) == 0);

	print_conf(nmq_conf);

	conf_fini(nmq_conf);
}

void
test_conf_parse_taos_multi_target_conflict(void)
{
#ifndef NNG_PLATFORM_WINDOWS
	char template[] = "/tmp/nanomq_taos_conf_XXXXXX";
	int fd = mkstemp(template);
	NUTS_TRUE(fd >= 0);

	FILE *fp = fdopen(fd, "w");
	NUTS_TRUE(fp != NULL);
	fprintf(fp,
	    "url=nmq-tcp://0.0.0.0:1883\n"
	    "rule_option=ON\n"
	    "rule_option.taos=enable\n"
	    "rule.taos.1.host=127.0.0.1\n"
	    "rule.taos.1.port=6041\n"
	    "rule.taos.1.username=root\n"
	    "rule.taos.1.password=taosdata\n"
	    "rule.taos.1.db=mqtt_rule\n"
	    "rule.taos.1.table=mqtt_data\n"
	    "rule.taos.event.publish.1.sql=\"SELECT * FROM \\\"sensor/1\\\"\"\n"
	    "rule.taos.2.host=127.0.0.1\n"
	    "rule.taos.2.port=6041\n"
	    "rule.taos.2.username=root\n"
	    "rule.taos.2.password=taosdata\n"
	    "rule.taos.2.db=another_db\n"
	    "rule.taos.2.table=other_table\n"
	    "rule.taos.event.publish.2.sql=\"SELECT * FROM \\\"sensor/2\\\"\"\n");
	fclose(fp);

	conf *nmq_conf = get_test_conf(template);
	NUTS_TRUE(nmq_conf != NULL);
	conf_parse(nmq_conf);
	NUTS_TRUE((nmq_conf->rule_eng.option & RULE_ENG_TAOS) == 0);
	if (nmq_conf->rule_eng.rules != NULL) {
		for (size_t i = 0; i < cvector_size(nmq_conf->rule_eng.rules); i++) {
			if (nmq_conf->rule_eng.rules[i].forword_type == RULE_FORWORD_TAOS) {
				NUTS_TRUE(nmq_conf->rule_eng.rules[i].enabled == false);
			}
		}
	}

	conf_fini(nmq_conf);
	unlink(template);
#endif
}

void
test_conf_parse_taos_same_db_different_table_allowed(void)
{
#ifndef NNG_PLATFORM_WINDOWS
	char template[] = "/tmp/nanomq_taos_conf_XXXXXX";
	int fd = mkstemp(template);
	NUTS_TRUE(fd >= 0);

	FILE *fp = fdopen(fd, "w");
	NUTS_TRUE(fp != NULL);
	fprintf(fp,
	    "url=nmq-tcp://0.0.0.0:1883\n"
	    "rule_option=ON\n"
	    "rule_option.taos=enable\n"
	    "rule.taos.1.host=127.0.0.1\n"
	    "rule.taos.1.port=6041\n"
	    "rule.taos.1.username=root\n"
	    "rule.taos.1.password=taosdata\n"
	    "rule.taos.1.db=mqtt_rule\n"
	    "rule.taos.1.table=mqtt_data\n"
	    "rule.taos.2.host=127.0.0.1\n"
	    "rule.taos.2.port=6041\n"
	    "rule.taos.2.username=root\n"
	    "rule.taos.2.password=taosdata\n"
	    "rule.taos.2.db=mqtt_rule\n"
	    "rule.taos.2.table=mqtt_status\n"
	    "rule.taos.event.publish.1.sql=\"SELECT * FROM \\\"sensor/1\\\"\"\n"
	    "rule.taos.event.publish.2.sql=\"SELECT * FROM \\\"sensor/2\\\"\"\n");
	fclose(fp);

	conf *nmq_conf = get_test_conf(template);
	NUTS_TRUE(nmq_conf != NULL);
	conf_parse(nmq_conf);
	NUTS_TRUE((nmq_conf->rule_eng.option & RULE_ENG_TAOS) != 0);
	NUTS_TRUE(nmq_conf->rule_eng.rules != NULL);

	size_t enabled_taos_rules = 0;
	for (size_t i = 0; i < cvector_size(nmq_conf->rule_eng.rules); i++) {
		if (nmq_conf->rule_eng.rules[i].forword_type == RULE_FORWORD_TAOS) {
			NUTS_TRUE(nmq_conf->rule_eng.rules[i].enabled == true);
			enabled_taos_rules++;
		}
	}
	NUTS_TRUE(enabled_taos_rules == 2);

	conf_fini(nmq_conf);
	unlink(template);
#endif
}

void
test_conf_parse_taos_four_topics_same_db_allowed(void)
{
#ifndef NNG_PLATFORM_WINDOWS
	char template[] = "/tmp/nanomq_taos_conf_XXXXXX";
	int fd = mkstemp(template);
	NUTS_TRUE(fd >= 0);

	FILE *fp = fdopen(fd, "w");
	NUTS_TRUE(fp != NULL);
	fprintf(fp,
	    "url=nmq-tcp://0.0.0.0:1883\n"
	    "rule_option=ON\n"
	    "rule_option.taos=enable\n"
	    "rule.taos.1.host=127.0.0.1\n"
	    "rule.taos.1.port=6041\n"
	    "rule.taos.1.username=root\n"
	    "rule.taos.1.password=taosdata\n"
	    "rule.taos.1.db=mqtt_rule\n"
	    "rule.taos.1.table=mqtt_data_1\n"
	    "rule.taos.2.host=127.0.0.1\n"
	    "rule.taos.2.port=6041\n"
	    "rule.taos.2.username=root\n"
	    "rule.taos.2.password=taosdata\n"
	    "rule.taos.2.db=mqtt_rule\n"
	    "rule.taos.2.table=mqtt_data_2\n"
	    "rule.taos.3.host=127.0.0.1\n"
	    "rule.taos.3.port=6041\n"
	    "rule.taos.3.username=root\n"
	    "rule.taos.3.password=taosdata\n"
	    "rule.taos.3.db=mqtt_rule\n"
	    "rule.taos.3.table=mqtt_data_3\n"
	    "rule.taos.4.host=127.0.0.1\n"
	    "rule.taos.4.port=6041\n"
	    "rule.taos.4.username=root\n"
	    "rule.taos.4.password=taosdata\n"
	    "rule.taos.4.db=mqtt_rule\n"
	    "rule.taos.4.table=mqtt_data_4\n"
	    "rule.taos.event.publish.1.sql=\"SELECT * FROM \\\"sensor/1\\\"\"\n"
	    "rule.taos.event.publish.2.sql=\"SELECT * FROM \\\"sensor/2\\\"\"\n"
	    "rule.taos.event.publish.3.sql=\"SELECT * FROM \\\"sensor/3\\\"\"\n"
	    "rule.taos.event.publish.4.sql=\"SELECT * FROM \\\"sensor/4\\\"\"\n");
	fclose(fp);

	conf *nmq_conf = get_test_conf(template);
	NUTS_TRUE(nmq_conf != NULL);
	conf_parse(nmq_conf);
	NUTS_TRUE((nmq_conf->rule_eng.option & RULE_ENG_TAOS) != 0);
	NUTS_TRUE(nmq_conf->rule_eng.rules != NULL);

	size_t enabled_taos_rules = 0;
	for (size_t i = 0; i < cvector_size(nmq_conf->rule_eng.rules); i++) {
		if (nmq_conf->rule_eng.rules[i].forword_type == RULE_FORWORD_TAOS) {
			NUTS_TRUE(nmq_conf->rule_eng.rules[i].enabled == true);
			enabled_taos_rules++;
		}
	}
	NUTS_TRUE(enabled_taos_rules == 4);

	conf_fini(nmq_conf);
	unlink(template);
#endif
}

void
test_conf_parse_taos_parser_field(void)
{
#ifndef NNG_PLATFORM_WINDOWS
	char template[] = "/tmp/nanomq_taos_conf_XXXXXX";
	int fd = mkstemp(template);
	NUTS_TRUE(fd >= 0);

	FILE *fp = fdopen(fd, "w");
	NUTS_TRUE(fp != NULL);
	fprintf(fp,
	    "url=nmq-tcp://0.0.0.0:1883\n"
	    "rule_option=ON\n"
	    "rule_option.taos=enable\n"
	    "rule.taos.1.host=127.0.0.1\n"
	    "rule.taos.1.port=6041\n"
	    "rule.taos.1.username=root\n"
	    "rule.taos.1.password=taosdata\n"
	    "rule.taos.1.db=mqtt_rule\n"
	    "rule.taos.1.table=weld_current_point\n"
	    "rule.taos.event.publish.1.sql=\"SELECT * FROM \\\"weld/+/+/+/+/+/telemetry/power/#\\\" WHERE payload.signal_type = 'current'\"\n"
	    "rule.taos.event.publish.1.parser=weld_telemetry\n");
	fclose(fp);

	conf *nmq_conf = get_test_conf(template);
	NUTS_TRUE(nmq_conf != NULL);
	conf_parse(nmq_conf);
	NUTS_TRUE((nmq_conf->rule_eng.option & RULE_ENG_TAOS) != 0);
	NUTS_TRUE(nmq_conf->rule_eng.rules != NULL);
	NUTS_TRUE(cvector_size(nmq_conf->rule_eng.rules) == 1);
	NUTS_TRUE(nmq_conf->rule_eng.rules[0].forword_type == RULE_FORWORD_TAOS);
	NUTS_TRUE(
	    nmq_conf->rule_eng.rules[0].taos->parser ==
	    RULE_TAOS_PARSER_WELD_TELEMETRY);

	conf_fini(nmq_conf);
	unlink(template);
#endif
}

void
test_conf_parse_ver2_taos_parser_field(void)
{
#ifndef NNG_PLATFORM_WINDOWS
	char template[] = "/tmp/nanomq_taos_hocon_conf_XXXXXX";
	int fd = mkstemp(template);
	NUTS_TRUE(fd >= 0);

	FILE *fp = fdopen(fd, "w");
	NUTS_TRUE(fp != NULL);
	fprintf(fp,
	    "listeners.tcp {\n"
	    "  bind = \"0.0.0.0:1883\"\n"
	    "}\n"
	    "rules.taos = [\n"
	    "  {\n"
	    "    conn = {\n"
	    "      host = \"127.0.0.1\"\n"
	    "      port = 6041\n"
	    "      username = \"root\"\n"
	    "      password = \"taosdata\"\n"
	    "      database = \"mqtt_rule\"\n"
	    "    }\n"
	    "    rules = [\n"
	    "      {\n"
	    "        sql = \"SELECT * FROM \\\"weld/+/+/+/+/+/telemetry/power/#\\\" WHERE payload.signal_type = 'current'\"\n"
	    "        table = \"weld_current_point\"\n"
	    "        parser = \"weld_telemetry\"\n"
	    "      }\n"
	    "    ]\n"
	    "  }\n"
	    "]\n");
	fclose(fp);

	conf *nmq_conf = get_test_conf(template);
	NUTS_TRUE(nmq_conf != NULL);
	conf_parse_ver2(nmq_conf);
	NUTS_TRUE((nmq_conf->rule_eng.option & RULE_ENG_TAOS) != 0);
	NUTS_TRUE(nmq_conf->rule_eng.rules != NULL);
	NUTS_TRUE(cvector_size(nmq_conf->rule_eng.rules) == 1);
	NUTS_TRUE(nmq_conf->rule_eng.rules[0].forword_type == RULE_FORWORD_TAOS);
	NUTS_TRUE(
	    nmq_conf->rule_eng.rules[0].taos->parser ==
	    RULE_TAOS_PARSER_WELD_TELEMETRY);

	conf_fini(nmq_conf);
	unlink(template);
#endif
}

void
test_conf_parse_taos_credential_conflict_out_of_order(void)
{
#ifndef NNG_PLATFORM_WINDOWS
	char template[] = "/tmp/nanomq_taos_conf_XXXXXX";
	int fd = mkstemp(template);
	NUTS_TRUE(fd >= 0);

	FILE *fp = fdopen(fd, "w");
	NUTS_TRUE(fp != NULL);
	fprintf(fp,
	    "url=nmq-tcp://0.0.0.0:1883\n"
	    "rule_option=ON\n"
	    "rule_option.taos=enable\n"
	    "rule.taos.1.host=127.0.0.1\n"
	    "rule.taos.1.port=6041\n"
	    "rule.taos.1.username=root\n"
	    "rule.taos.1.password=taosdata\n"
	    "rule.taos.1.db=mqtt_rule\n"
	    "rule.taos.1.table=mqtt_data\n"
	    "rule.taos.2.host=127.0.0.1\n"
	    "rule.taos.2.port=6041\n"
	    "rule.taos.2.username=other\n"
	    "rule.taos.2.password=secret\n"
	    "rule.taos.2.db=mqtt_rule\n"
	    "rule.taos.2.table=mqtt_data\n"
	    "rule.taos.event.publish.1.sql=\"SELECT * FROM \\\"sensor/1\\\"\"\n"
	    "rule.taos.event.publish.2.sql=\"SELECT * FROM \\\"sensor/2\\\"\"\n");
	fclose(fp);

	conf *nmq_conf = get_test_conf(template);
	NUTS_TRUE(nmq_conf != NULL);
	conf_parse(nmq_conf);
	NUTS_TRUE((nmq_conf->rule_eng.option & RULE_ENG_TAOS) == 0);
	if (nmq_conf->rule_eng.rules != NULL) {
		for (size_t i = 0; i < cvector_size(nmq_conf->rule_eng.rules); i++) {
			if (nmq_conf->rule_eng.rules[i].forword_type == RULE_FORWORD_TAOS) {
				NUTS_TRUE(nmq_conf->rule_eng.rules[i].enabled == false);
			}
		}
	}

	conf_fini(nmq_conf);
	unlink(template);
#endif
}

NUTS_TESTS = {
   {"get size", test_get_size},
   {"get time", test_get_time},
   {"conf parse v2", test_conf_parse_ver2},
   {"conf parse", test_conf_parse},
   {"conf parse taos multi target conflict", test_conf_parse_taos_multi_target_conflict},
   {"conf parse taos same db different table allowed", test_conf_parse_taos_same_db_different_table_allowed},
   {"conf parse taos four topics same db allowed", test_conf_parse_taos_four_topics_same_db_allowed},
   {"conf parse taos parser field", test_conf_parse_taos_parser_field},
   {"conf parse ver2 taos parser field", test_conf_parse_ver2_taos_parser_field},
   {"conf parse taos credential conflict out of order", test_conf_parse_taos_credential_conflict_out_of_order},
   {NULL, NULL}
};
