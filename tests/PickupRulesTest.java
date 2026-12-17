package com.qi.vovotool;

import java.util.Arrays;
import java.util.HashSet;
import java.util.Set;

public final class PickupRulesTest {
    private static Set<String> allowed(int mask,int list,String names){
        return new HashSet<>(Arrays.asList(PickupRules.allowed(mask,list,names)));
    }
    public static void main(String[] args){
        int all=PickupRules.ALL,white=PickupRules.WHITE;
        String[] samples={"史莱姆凝液","史莱姆清","史莱姆原浆","混沌炉心","教官的胸花","薄荷"};
        Set<String> labels=allowed(all,0,"");
        assert labels.size()==705;
        assert !labels.contains("调查")&&!labels.contains("对话");
        for(int i=0;i<samples.length;i++){
            assert allowed(1<<i,white,String.join(" ",samples)).equals(java.util.Collections.singleton(samples[i]));
            assert !allowed(all^(1<<i),0,"").contains(samples[i]);
        }
        assert allowed(0,0,"").isEmpty()&&allowed(all,white,"").isEmpty();
        assert allowed(all,white,"生命核 调查 对话").isEmpty();
        assert allowed(all,white,"薄荷\n薄荷　甜甜花，史莱姆凝液").size()==3;
        assert allowed(all,white,"鳗肉").contains("深海鳗鳗");
        for(int i=0;i<white;i++){
            Set<String> filtered=allowed(all,i,"螃蟹 生命核 混沌炉心");
            assert filtered.contains("异界生命核")&&!filtered.contains("混沌炉心");
            assert !filtered.contains("太阳蟹")&&!filtered.contains("螃蟹");
            assert !PickupRules.listKey(i).equals(PickupRules.listKey(i+1));
        }
        System.out.println("PASS: pickup categories, exact lists, unknown items and creature aliases");
    }
}
