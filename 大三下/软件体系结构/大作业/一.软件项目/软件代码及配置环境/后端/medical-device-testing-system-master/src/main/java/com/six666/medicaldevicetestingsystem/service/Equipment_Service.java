package com.six666.medicaldevicetestingsystem.service;

import com.six666.medicaldevicetestingsystem.dto.Equipment_Scheme_DTO;
import com.six666.medicaldevicetestingsystem.entity.EquipmentList;
import java.util.List;

public interface Equipment_Service {
    List<EquipmentList> get_equipment_by_project(int project_id);
    List<Equipment_Scheme_DTO> get_scheme_by_equipment(int machine_id);
    Boolean add_equip(int project_id,String equipment_name);
    int get_project_id_by_equipment_id(int equipment_id);
}
