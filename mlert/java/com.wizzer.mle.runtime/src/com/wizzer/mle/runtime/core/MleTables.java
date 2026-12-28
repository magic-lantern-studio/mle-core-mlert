/*
 * MleTables.java
 * Created on Aug 30, 2004
 */

// COPYRIGHT_BEGIN
//
// The MIT License (MIT)
//
// Copyright (c) 2000-2026 Wizzer Works
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//
//  For information concerning this header file, contact Mark S. Millard,
//  of Wizzer Works at msm@wizzerworks.com.
//
//  More information concerning Wizzer Works may be found at
//
//      http://www.wizzerworks.com
//
// COPYRIGHT_END

// Declare package.
package com.wizzer.mle.runtime.core;

// Import standard Java packages.
import java.util.Vector;
import java.lang.reflect.InvocationTargetException;
import java.util.Observable;


/**
 * This class is used to define and register the tables generated for a
 * Magic Lantern application.
 * 
 * @author Mark S. Millard
 */
public class MleTables extends Observable
{
    // The Singleton instance of the tables.
    private static MleTables g_theTables = null;
    
    /** The collection of Actor properties. */
    public static Vector<MleRTPropertyEntry> g_mleRTActorProperties = null;
    /** The collection of Set properties. */
    public static Vector<MleRTPropertyEntry> g_mleRTSetProperties = null;
    /** The collection of Actor classes. */
    public static Vector<MleRTActorClassEntry> g_mleRTActorClass = null;
    /** The collection of Role classes. */
    public static Vector<MleRTRoleClassEntry> g_mleRTRoleClass = null;
    /** The collection of Set classes. */
    public static Vector<MleRTSetClassEntry> g_mleRTSetClass = null;
    /** The collection of Sets. */
    public static Vector<MleRTSetEntry> g_mleRTSet = null;
    /** The collection of Group classes. */
    public static Vector<MleRTGroupClassEntry> g_mleRTGroupClass = null;
    /** The collection of Scene classes. */
    public static Vector<MleRTSceneClassEntry> g_mleRTSceneClass = null;
    /** The collection of MediaRefs. */
    public static Vector<MleRTMediaRefEntry> g_mleRTMediaRef = null;
	/**
	 * This table gives the playprint chunk number for the corresponding
	 * set in the mleRTSet table.
	 */
	public static int g_mleRTSetChunk[] = null;
    /**
     * This table gives the playprint chunk number for the corresponding
     * group in the mleRTGroup table.
     */
	public static int g_mleRTGroupChunk[]  = null;
	/**
	 * This table gives the playprint chunk number for the corresponding
	 * scene in the mleRTScene table.
	 */
	public static int g_mleRTSceneChunk[] = null;
	/**
	 * The boot Scene.
	 */
	public static int g_mleBootScene = -1;

    // Hide the default constructor.
    private MleTables()
    {
        super();
        g_mleRTActorProperties = new Vector<>();
        g_mleRTSetProperties = new Vector<>();
        g_mleRTActorClass = new Vector<>();
        g_mleRTRoleClass = new Vector<>();
        g_mleRTSetClass = new Vector<>();
        g_mleRTSet = new Vector<>();
        g_mleRTGroupClass = new Vector<>();
        g_mleRTSceneClass = new Vector<>();
        g_mleRTMediaRef = new Vector<>();
    }
    
    /**
     * Get the Singleton instance of the table manager.
     * 
     * @return A reference to the <code>MleTables</code> is returned.
     */
    public static MleTables getInstance()
    {
        if (g_theTables == null)
            g_theTables = new MleTables();
        return g_theTables;
    }

    /**
	 * This class is a runtime Actor/Set Property Table Entry.
	 */
	public static class MleRTPropertyEntry
	{
	    public MleRTPropertyEntry(String classname, String fieldname)
	    {
	        m_classname = classname;
	        m_fieldname = fieldname;
	    }
	    
        /**
         * Get the property field.
         * 
         * @return The name of the field is returned.
         */
	    public String getProperty()
	    {
	        return m_fieldname;
	    }
	    
	    // The name of the Class.
	    public String m_classname;
	    // The name of the Field.
	    public String m_fieldname;
	}

	/**
	 * This class is a runtime Actor Type Table Entry.
	 */
	public static class MleRTActorClassEntry
	{
	    public MleRTActorClassEntry(String classname, int offset)
	    {
	        m_classname = classname;
	        m_offset = offset;
	    }
	    
	    public Object createActor()
	        throws MleRuntimeException
	    {
	        Object actor = null;
	        try
	        {
	            Class<?> actorClass = Class.forName(m_classname);
	            actor = actorClass.getDeclaredConstructor().newInstance();
	        } catch (ClassNotFoundException ex)
	        {
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (InstantiationException ex)
	        {
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (IllegalAccessException ex)
	        {
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (InvocationTargetException ex)
	        {
	        	throw new MleRuntimeException(ex.getMessage());
	        } catch (NoSuchMethodException ex)
	        {
	        	throw new MleRuntimeException(ex.getMessage());
	        }
	        return actor;
	    }
	     
        /** The class name for invoking the default constructor. */
	    public String m_classname;
        /** The property table offset. */
	    public int m_offset;
	}

	/**
	 * This class is a runtime Role Type Table Entry
	 */
	public static class MleRTRoleClassEntry
	{
	    public MleRTRoleClassEntry(String classname)
	    {
	        m_classname = classname;
	    }
	    
	    public Object createRole(MleActor actor)
        	throws MleRuntimeException
        {
	        Object role = null;
	        try
	        {
	            Class<?> roleClass = Class.forName(m_classname);
	            role = roleClass.getDeclaredConstructor().newInstance();
	            ((MleRole)role).setActor(actor);
	        } catch (ClassNotFoundException ex)
	        {
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (InstantiationException ex)
	        {
	            System.out.println(ex.getMessage());
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (IllegalAccessException ex)
	        {
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (InvocationTargetException ex)
	        {
	        	throw new MleRuntimeException(ex.getMessage());
	        } catch (NoSuchMethodException ex)
	        {
	        	throw new MleRuntimeException(ex.getMessage());
	        }
	        return role;
        }
	    
	    /** The class name for invoking the default constructor. */
	    public String m_classname;
	}

	/**
	 * This class is a runtime Set Type Table Entry.
	 */
	public static class MleRTSetClassEntry
	{
	    public MleRTSetClassEntry(String classname, int offset)
	    {
	        m_classname = classname;
	        m_offset = offset;
	    }
	    
	    public Object createSet()
	        throws MleRuntimeException
	    {
	        Object set = null;
	        try
	        {
	            Class<?> setClass = Class.forName(m_classname);
	            set = setClass.getDeclaredConstructor().newInstance();
	        } catch (ClassNotFoundException ex)
	        {
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (InstantiationException ex)
	        {
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (IllegalAccessException ex)
	        {
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (InvocationTargetException ex)
	        {
	        	throw new MleRuntimeException(ex.getMessage());
	        } catch (NoSuchMethodException ex)
	        {
	        	throw new MleRuntimeException(ex.getMessage());
	        }
	        return set;
	    }
	    
	    /** The class name for invoking the default constructor. */
	    public String m_classname;
	    /** The property table offset. */
	    public int m_offset;
	}

	/**
	 * This class is a runtime Set Table Entry.
	 */
	public static class MleRTSetEntry
	{
	    public MleRTSetEntry(String classname, MleSet set)
	    {
	        m_classname = classname;
	        m_theSet = set;
	    }
	    
	    /** The class name for invoking the default constructor. */
	    public String m_classname;
	    /** A reference to the instance. */
	    public MleSet m_theSet;
	}

	/**
	 * This class is a runtime Group Type Table Entry.
	 */
	public static class MleRTGroupClassEntry
	{
	    public MleRTGroupClassEntry(String classname)
	    {
	         m_classname = classname;
	    }

	    public Object createGroup()
        	throws MleRuntimeException
        {
	        Object group = null;
	        try
	        {
	            Class<?> groupClass = Class.forName(m_classname);
	            group = groupClass.getDeclaredConstructor().newInstance();
	        } catch (ClassNotFoundException ex)
	        {
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (InstantiationException ex)
	        {
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (IllegalAccessException ex)
	        {
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (InvocationTargetException ex)
	        {
	        	throw new MleRuntimeException(ex.getMessage());
	        } catch (NoSuchMethodException ex)
	        {
	        	throw new MleRuntimeException(ex.getMessage());
	        }
	        return group;
        }

	    /** The class name for invoking the default constructor. */
	    public String m_classname;
	};

	/**
	 * This class is a runtime Scene Type Table Entry.
	 */
	public static class MleRTSceneClassEntry
	{
	    public MleRTSceneClassEntry(String classname)
	    {
	        m_classname = classname;
	    }

	    public Object createScene()
        	throws MleRuntimeException
        {
	        Object scene = null;
	        try
	        {
	            Class<?> sceneClass = Class.forName(m_classname);
	            scene = sceneClass.getDeclaredConstructor().newInstance();
	        } catch (ClassNotFoundException ex)
	        {
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (InstantiationException ex)
	        {
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (IllegalAccessException ex)
	        {
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (InvocationTargetException ex)
	        {
	        	throw new MleRuntimeException(ex.getMessage());
	        } catch (NoSuchMethodException ex)
	        {
	        	throw new MleRuntimeException(ex.getMessage());
	        }
	        return scene;
        }
	     
	    /** The class name for invoking the default constructor. */
	    public String m_classname;
	}

	/**
	 * This class is a runtime Media Reference Table Entry.
	 */
	public static class MleRTMediaRefEntry
	{
	    public MleRTMediaRefEntry(String classname)
	    {
	        m_classname = classname;
	    }
	    
	    public Object createMediaRef()
    		throws MleRuntimeException
        {
	        Object mref = null;
	        try
	        {
	            Class<?> mrefClass = Class.forName(m_classname);
	            mref = mrefClass.getDeclaredConstructor().newInstance();
	        } catch (ClassNotFoundException ex)
	        {
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (InstantiationException ex)
	        {
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (IllegalAccessException ex)
	        {
	            throw new MleRuntimeException(ex.getMessage());
	        } catch (InvocationTargetException ex)
	        {
	        	throw new MleRuntimeException(ex.getMessage());
	        } catch (NoSuchMethodException ex)
	        {
	        	throw new MleRuntimeException(ex.getMessage());
	        }
	        return mref;
	    }
	    
	    /** The class name for invoking the default constructor. */
	    public String m_classname;
	}
	
	/**
	 * Add an Actor Property entry.
	 * 
	 * @param property The entry to add.
	 * 
	 * @return If the property is successfully added, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the entry
	 * is not an instance of <code>MleRTPropertyEntry</code>.
	 */
	public boolean addActorProperty(MleRTPropertyEntry property)
	    throws MleRuntimeException
	{
	    boolean retValue = true;
	    
	    if (! (property instanceof MleRTPropertyEntry))
	        throw new MleRuntimeException("Not an Actor property.");
	    g_mleRTActorProperties.addElement(property);
	    
	    // Notify observers of change.
	    this.setChanged();
	    this.notifyObservers(property);
	    
	    return retValue;
	}
	
	/**
	 * Remove an Actor Property entry.
	 * 
	 * @param property The entry to remove.
	 * 
	 * @return If the property is successfully removed, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the entry
	 * is not an instance of <code>MleRTPropertyEntry</code>.
	 */
	public boolean removeActorProperty(MleRTPropertyEntry property)
        throws MleRuntimeException
	{
	    boolean retValue = false;
	    
	    if (! (property instanceof MleRTPropertyEntry))
	        throw new MleRuntimeException("Not an Actor property.");
	    retValue = g_mleRTActorProperties.removeElement(property);
	    
	    // Notify observers of change.
	    this.setChanged();
	    this.notifyObservers(property);
	    
	    return retValue;
	}
	
	/**
	 * Add a Set Property entry.
	 * 
	 * @param property The entry to add.
	 * 
	 * @return If the property is successfully added, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the entry
	 * is not an instance of <code>MleRTPropertyEntry</code>.
	 */
	public boolean addSetProperty(MleRTPropertyEntry property)
        throws MleRuntimeException
	{
	    boolean retValue = true;
	    
	    if (! (property instanceof MleRTPropertyEntry))
	        throw new MleRuntimeException("Not a Set property.");
	    g_mleRTSetProperties.addElement(property);
	    
	    // Notify observers of change.
	    this.setChanged();
	    this.notifyObservers(property);
	    
	    return retValue;
	}
	
	/**
	 * Remove a Set Property entry.
	 * 
	 * @param property The entry to remove.
	 * 
	 * @return If the property is successfully removed, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the entry
	 * is not an instance of <code>MleRTPropertyEntry</code>.
	 */
	public boolean removeSetProperty(MleRTPropertyEntry property)
        throws MleRuntimeException
	{
	    boolean retValue = false;
	    
	    if (! (property instanceof MleRTPropertyEntry))
	        throw new MleRuntimeException("Not a Set property.");
	    retValue = g_mleRTSetProperties.removeElement(property);
	    
	    // Notify observers of change.
	    this.setChanged();
	    this.notifyObservers(property);
	    
	    return retValue;
	}
	
	/**
	 * Add an Actor Class entry.
	 * 
	 * @param clazz The entry to add.
	 * 
	 * @return If the class is successfully added, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the entry
	 * is not an instance of <code>MleRTActorClassEntry</code>.
	 */
	public boolean addActorClass(MleRTActorClassEntry clazz)
        throws MleRuntimeException
	{
	    boolean retValue = true;
	    
	    if (! (clazz instanceof MleRTActorClassEntry))
	        throw new MleRuntimeException("Not a Actor class.");
	    g_mleRTActorClass.addElement(clazz);
	    
	    // Notify observers of change.
	    this.setChanged();
	    this.notifyObservers(clazz);
	    
	    return retValue;
	}
	
	/**
	 * Remove an Actor Class entry.
	 * 
	 * @param clazz The entry to remove.
	 * 
	 * @return If the class is successfully removed, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the entry
	 * is not an instance of <code>MleRTActorClassEntry</code>.
	 */
	public boolean removeActorClass(MleRTActorClassEntry clazz)
        throws MleRuntimeException
	{
	    boolean retValue = false;
	    
	    if (! (clazz instanceof MleRTActorClassEntry))
	        throw new MleRuntimeException("Not a Actor class.");
	    retValue = g_mleRTActorClass.removeElement(clazz);
	    
	    // Notfiy observers of change.
	    this.setChanged();
	    this.notifyObservers(clazz);
	    
	    return retValue;
	}
	
	/**
	 * Add a Role Class entry.
	 * 
	 * @param clazz The entry to add.
	 * 
	 * @return If the class is successfully added, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the entry
	 * is not an instance of <code>MleRTRoleClassEntry</code>.
	 */
	public boolean addRoleClass(MleRTRoleClassEntry clazz)
        throws MleRuntimeException
	{
	    boolean retValue = true;
	    
	    if (! (clazz instanceof MleRTRoleClassEntry))
	        throw new MleRuntimeException("Not a Role class.");
	    g_mleRTRoleClass.addElement(clazz);
	    
	    // Notfiy observers of change.
	    this.setChanged();
	    this.notifyObservers(clazz);
	    
	    return retValue;
	}
	
	/**
	 * Remove a Role Class entry.
	 * 
	 * @param clazz The entry to remove.
	 * 
	 * @return If the class is successfully removed, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the entry
	 * is not an instance of <code>MleRTRoleClassEntry</code>.
	 */
	public boolean removeRoleClass(MleRTRoleClassEntry clazz)
        throws MleRuntimeException
	{
	    boolean retValue = false;
	    
	    if (! (clazz instanceof MleRTRoleClassEntry))
	        throw new MleRuntimeException("Not a Role class.");
	    retValue = g_mleRTRoleClass.removeElement(clazz);
	    
	    // Notify observers of change.
	    this.setChanged();
	    this.notifyObservers(clazz);
	    
	    return retValue;
	}
	
	/**
	 * Add a Set Class entry.
	 * 
	 * @param clazz The entry to add.
	 * 
	 * @return If the class is successfully added, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the entry
	 * is not an instance of <code>MleRTSetClassEntry</code>.
	 */
	public boolean addSetClass(MleRTSetClassEntry clazz)
        throws MleRuntimeException
	{
	    boolean retValue = true;
	    
	    if (! (clazz instanceof MleRTSetClassEntry))
	        throw new MleRuntimeException("Not a Set class.");
	    g_mleRTSetClass.addElement(clazz);
	    
	    // Notify observers of change.
	    this.setChanged();
	    this.notifyObservers(clazz);
	    
	    return retValue;
	}
	
	/**
	 * Remove a Set Class entry.
	 * 
	 * @param clazz The entry to remove.
	 * 
	 * @return If the class is successfully removed, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the entry
	 * is not an instance of <code>MleRTSetClassEntry</code>.
	 */
	public boolean removeSetClass(MleRTSetClassEntry clazz)
        throws MleRuntimeException
	{
	    boolean retValue = false;
	    
	    if (! (clazz instanceof MleRTSetClassEntry))
	        throw new MleRuntimeException("Not a Set class.");
	    retValue = g_mleRTSetClass.removeElement(clazz);
	    
	    // Notify observers of change.
	    this.setChanged();
	    this.notifyObservers(clazz);
	    
	    return retValue;
	}
	
	/**
	 * Add a Group Class entry.
	 * 
	 * @param clazz The entry to add.
	 * 
	 * @return If the class is successfully added, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the entry
	 * is not an instance of <code>MleRTGroupClassEntry</code>.
	 */
	public boolean addGroupClass(MleRTGroupClassEntry clazz)
        throws MleRuntimeException
	{
	    boolean retValue = true;
	    
	    if (! (clazz instanceof MleRTGroupClassEntry))
	        throw new MleRuntimeException("Not a Group class.");
	    g_mleRTGroupClass.addElement(clazz);
	    
	    // Notify observers of change.
	    this.setChanged();
	    this.notifyObservers(clazz);
	    
	    return retValue;
	}
	
	/**
	 * Remove a Group Class entry.
	 * 
	 * @param clazz The entry to remove.
	 * 
	 * @return If the class is successfully removed, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the entry
	 * is not an instance of <code>MleRTGroupClassEntry</code>.
	 */
	public boolean removeGroupClass(MleRTGroupClassEntry clazz)
        throws MleRuntimeException
	{
	    boolean retValue = false;
	    
	    if (! (clazz instanceof MleRTGroupClassEntry))
	        throw new MleRuntimeException("Not a Group class.");
	    retValue = g_mleRTGroupClass.removeElement(clazz);
	    
	    // Notify observers of change.
	    this.setChanged();
	    this.notifyObservers(clazz);
	    
	    return retValue;
	}
	
	/**
	 * Add a Scene Class entry.
	 * 
	 * @param clazz The entry to add.
	 * 
	 * @return If the class is successfully added, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the entry
	 * is not an instance of <code>MleRTScemeClassEntry</code>.
	 */
	public boolean addSceneClass(MleRTSceneClassEntry clazz)
        throws MleRuntimeException
	{
	    boolean retValue = true;
	    
	    if (! (clazz instanceof MleRTSceneClassEntry))
	        throw new MleRuntimeException("Not a Scene class.");
	    g_mleRTSceneClass.addElement(clazz);
	    
	    // Notify observers of change.
	    this.setChanged();
	    this.notifyObservers(clazz);
	    
	    return retValue;
	}
	
	/**
	 * Remove a Scene Class entry.
	 * 
	 * @param clazz The entry to remove.
	 * 
	 * @return If the class is successfully removed, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the entry
	 * is not an instance of <code>MleRTSceneClassEntry</code>.
	 */
	public boolean removeSceneClass(MleRTSceneClassEntry clazz)
        throws MleRuntimeException
	{
	    boolean retValue = false;
	    
	    if (! (clazz instanceof MleRTSceneClassEntry))
	        throw new MleRuntimeException("Not a Scene class.");
	    retValue = g_mleRTSceneClass.removeElement(clazz);
	    
	    // Notify observers of change.
	    this.setChanged();
	    this.notifyObservers(clazz);
	    
	    return retValue;
	}
	
	/**
	 * Add a Set entry.
	 * 
	 * @param set The Set entry to add.
	 * 
	 * @return If the set is successfully added, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the entry
	 * is not an instance of <code>MleRTSetEntry</code>.
	 */
	public boolean addSet(MleRTSetEntry set)
        throws MleRuntimeException
	{
	    boolean retValue = true;
	    
	    if (! (set instanceof MleRTSetEntry))
	        throw new MleRuntimeException("Not a Set.");
	    g_mleRTSet.addElement(set);
	    
	    // Notify observers of change.
	    this.setChanged();
	    this.notifyObservers(set);
	    
	    return retValue;
	}
	
	/**
	 * Remove a Set entry.
	 * 
	 * @param set The Set entry to remove.
	 * 
	 * @return If the set is successfully removed, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the emtry
	 * is not an instance of <code>MleRTSetClassEntry</code>.
	 */
	public boolean removeSet(MleRTSetEntry set)
        throws MleRuntimeException
	{
	    boolean retValue = false;
	    
	    if (! (set instanceof MleRTSetEntry))
	        throw new MleRuntimeException("Not a Set.");
	    retValue = g_mleRTSet.removeElement(set);
	    
	    // Notify observers of change.
	    this.setChanged();
	    this.notifyObservers(set);
	    
	    return retValue;
	}
	
	/**
	 * Add a Media Reference entry.
	 * 
	 * @param mediaref The Media Reference entry to add.
	 * 
	 * @return If the media reference is successfully added, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the entry
	 * is not an instance of <code>MleRTMediaRefEntry</code>.
	 */
	public boolean addMediaRef(MleRTMediaRefEntry mediaref)
        throws MleRuntimeException
	{
	    boolean retValue = true;
	    
	    if (! (mediaref instanceof MleRTMediaRefEntry))
	        throw new MleRuntimeException("Not a MediaRef.");
	    g_mleRTMediaRef.addElement(mediaref);
	    
	    // Notify observers of change.
	    this.setChanged();
	    this.notifyObservers(mediaref);
	    
	    return retValue;
	}
	
	/**
	 * Remove a Media Reference entry.
	 * 
	 * @param mediaref The Media Reference entry to remove.
	 * 
	 * @return If the media reference is successfully removed, then <b>true</b>
	 * will be returned. Otherwise, <b>false</b> will be returned.
	 * 
	 * @throws MleRuntimeException This exception is thrown if the entry
	 * is not an instance of <code>MleRTMediaRefEntry</code>.
	 */
	public boolean removeMediaRef(MleRTMediaRefEntry mediaref)
        throws MleRuntimeException
	{
	    boolean retValue = false;
	    
	    if (! (mediaref instanceof MleRTMediaRefEntry))
	        throw new MleRuntimeException("Not a MediaRef.");
	    retValue = g_mleRTMediaRef.removeElement(mediaref);
	    
	    // Notify observers of change.
	    this.setChanged();
	    this.notifyObservers(mediaref);
	    
	    return retValue;
	}
	
	/**
	 * Register the specified Magic Lantern Object.
	 * <p>
	 * Note that this class does not actually manage the registration
	 * of the MLE Object. Instead it passes the Object on to any
	 * Observers so that they can determine whether to register the
	 * Object or not.
	 * </p>
	 * 
	 * @param obj The MLE Object to register.
	 */
	public void registerObject(IMleObject obj)
	{
	    if (this.countObservers() > 0)
	    {
	        // Notify observers of change.
	        this.setChanged();
	        this.notifyObservers(obj);
	    }
	}

	/**
	 * Unregister the specified Magic Lantern Object.
	 * <p>
	 * Note that this class does not actually manage the registration
	 * of the MLE Object. Instead it passes the Object on to any
	 * Observers so that they can determine whether to unregister the
	 * Object or not.
	 * </p>
	 * 
	 * @param obj The MLE Object to unregister.
	 */
	public void unregisterObject(IMleObject obj)
	{
	    if (this.countObservers() > 0)
	    {
		    // Notify observers of change.
		    this.setChanged();
		    this.notifyObservers(obj);
	    }
	}

}
