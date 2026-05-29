package com.six666.medicaldevicetestingsystem.service;

import com.six666.medicaldevicetestingsystem.entity.MessageList;

import java.util.List;

public interface MessageList_Service {
    List<MessageList> get_message_list_by_type(String type);
    boolean create_message(MessageList message_list);
    boolean finish(Integer message_list);
    List<MessageList> get_all_message();
}
