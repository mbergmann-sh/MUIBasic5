/* times.rexx TOOL...: seconds for each program, three times each */
parse arg tools
address command
do while tools ~= ''
    parse var tools tool tools
    line = left(tool, 12)
    do p = 1 to 6
        name = word('count single double sine text long', p)
        command = 'MB5TEST:cpubench/'tool' --dialect amigabasic '
        if name = 'long' then command = command'--runtime MB5TEST:build --compile MB5TEST:cpu040/long.bas RAM:long'
        else command = command'--run MB5TEST:cpu040/'name'.bas'
        best = 1000
        do 3
            call time 'R'
            command '>RAM:'name'.'tool
            best = min(best, time('E'))
        end
        line = line right(name best, 13)
    end
    say line
end
