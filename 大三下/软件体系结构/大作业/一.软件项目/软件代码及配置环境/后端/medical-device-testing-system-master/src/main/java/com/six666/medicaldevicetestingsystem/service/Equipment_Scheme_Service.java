package com.six666.medicaldevicetestingsystem.service;

import com.six666.medicaldevicetestingsystem.dto.Equipment_Scheme_DTO;
import com.six666.medicaldevicetestingsystem.entity.EquipmentScheme;

public interface Equipment_Scheme_Service {
    Equipment_Scheme_DTO get_equipment_scheme_by_id(int id);
    boolean add_or_update_pic(int scheme_id,int pic_id);
    boolean add_or_update_pdf(int scheme_id,int pdf_id);
    int get_equip_id_by_scheme_id(int scheme_id);
    boolean add_scheme(int equipment_id,String scheme_name,String source);
    EquipmentScheme get_by_id(int id);
}
