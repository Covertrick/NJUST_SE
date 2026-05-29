package com.six666.medicaldevicetestingsystem.service;

import java.util.List;
import java.util.Map;

public interface Export_Service {
    List<Map<String, String>> export_equip_order();
    String[] get_equip_head();
    String[] get_people_order();
    List<Map<String, String>> export_people_order();
    List<Map<String, String>> export_sample_order();
    String[] get_sample_head();
    List<Map<String,String>> export_message_list();
    String[] get_message_head();
    List<Map<String, String>> export_compare_plan_order();
    String[] get_compare_plan_order();
}
